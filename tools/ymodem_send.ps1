param(
    [Parameter(Mandatory)][string]$File,
    [int]$MaxPackets = 0,
    [switch]$Timing,
    [string]$Name = '',
    [string]$Port = 'COM19'
)
# YMODEM sender for the grblHAL sdcard plugin (sdcard/ymodem.c): the receiver does NOT send an initial 'C',
# so packet 0 is sent right away. 1024-byte packets, CRC16-CCITT (XMODEM, init 0).
# Firmware update test from a PC (docs/panel_board_update.md):
#   .\tools\ymodem_send.ps1 -File .pio\build\CREALITY_V427_LASER\firmware.bin -Name fw1601.bin -Port COM19
# then $REBOOT. -MaxPackets n aborts after n packets, -Timing prints the time of every packet.
$ACK = 0x06; $NAK = 0x15; $CAN = 0x18; $EOT = 0x04; $SOH = 0x01; $STX = 0x02

function Get-Crc16([byte[]]$d) {
    $crc = 0
    foreach ($b in $d) {
        $crc = $crc -bxor ([int]$b -shl 8)
        for ($i = 0; $i -lt 8; $i++) {
            if ($crc -band 0x8000) { $crc = (($crc -shl 1) -bxor 0x1021) -band 0xFFFF } else { $crc = ($crc -shl 1) -band 0xFFFF }
        }
    }
    return $crc
}

function New-Packet([int]$seq, [byte[]]$payload) {
    $hdr = if ($payload.Length -eq 128) { $SOH } else { $STX }
    $crc = Get-Crc16 $payload
    $p = New-Object byte[] ($payload.Length + 5)
    $p[0] = $hdr; $p[1] = $seq -band 0xFF; $p[2] = 0xFF - ($seq -band 0xFF)
    [Array]::Copy($payload, 0, $p, 3, $payload.Length)
    $p[$p.Length - 2] = ($crc -shr 8) -band 0xFF; $p[$p.Length - 1] = $crc -band 0xFF
    return ,$p
}

# Wait for one of the protocol bytes; everything else is collected as text and printed.
function Wait-Reply($sp, [int]$timeoutMs, [byte[]]$want) {
    $sw = [Diagnostics.Stopwatch]::StartNew(); $text = ''
    while ($sw.ElapsedMilliseconds -lt $timeoutMs) {
        if ($sp.BytesToRead -gt 0) {
            $b = $sp.ReadByte()
            if ($want -contains $b) { if ($text.Trim()) { Write-Host "<< $($text.Trim())" }; return $b }
            $text += [char]$b
        } else { Start-Sleep -Milliseconds 2 }
    }
    if ($text.Trim()) { Write-Host "<< $($text.Trim())" }
    return -1
}

function Send-Packet($sp, [byte[]]$pkt, [string]$label, [switch]$ExpectC) {
    for ($try = 1; $try -le 10; $try++) {
        $t0 = [Diagnostics.Stopwatch]::StartNew()
        $sp.Write($pkt, 0, $pkt.Length)
        $tw = $t0.ElapsedMilliseconds
        $r = Wait-Reply $sp 3000 @($ACK, $NAK, $CAN)
        if ($script:Timing) { Write-Host ("  {0}: write {1} ms, reply 0x{2:X2} after {3} ms" -f $label, $tw, $r, $t0.ElapsedMilliseconds) }
        if ($r -eq $ACK) {
            if ($ExpectC) { $null = Wait-Reply $sp 2000 @(0x43) }
            return $true
        }
        if ($r -eq $CAN) { Write-Host "!! $label`: CAN from receiver"; return $false }
        Write-Host "!! $label`: $(if ($r -eq $NAK) {'NAK'} else {'timeout'}), retry $try"
    }
    return $false
}

$data = [IO.File]::ReadAllBytes($File)
if (-not $Name) { $Name = [IO.Path]::GetFileName($File) }

$sp = New-Object System.IO.Ports.SerialPort $Port, 115200, 'None', 8, 'One'
$sp.DtrEnable = $false; $sp.RtsEnable = $false
$sp.Open()
try {
    Start-Sleep -Milliseconds 150
    $null = $sp.ReadExisting()
    $sw = [Diagnostics.Stopwatch]::StartNew()

    # Packet 0: "name\0size\0", 128 bytes
    $p0 = New-Object byte[] 128
    $hdr = [Text.Encoding]::ASCII.GetBytes("$Name`0$($data.Length)`0")
    [Array]::Copy($hdr, $p0, $hdr.Length)
    if (-not (Send-Packet $sp (New-Packet 0 $p0) 'packet 0' -ExpectC)) { throw 'packet 0 rejected' }
    Write-Output "packet 0 OK ($Name, $($data.Length) B)"

    $seq = 1
    for ($off = 0; $off -lt $data.Length; $off += 1024) {
        $chunk = New-Object byte[] 1024
        for ($i = 0; $i -lt 1024; $i++) { $chunk[$i] = 0x1A }
        [Array]::Copy($data, $off, $chunk, 0, [Math]::Min(1024, $data.Length - $off))
        if (-not (Send-Packet $sp (New-Packet $seq $chunk) "packet $seq")) { throw "packet $seq failed" }
        if ($seq -le 5) { Write-Output ("packet {0} ACK at {1:N2} s" -f $seq, $sw.Elapsed.TotalSeconds) }
        if ($MaxPackets -and $seq -ge $MaxPackets) { $sp.Write([byte[]]@($CAN, $CAN), 0, 2); Write-Output "aborted after $seq packets"; return }
        if ($seq % 20 -eq 0) { Write-Output ("{0,4} KB  {1:N1} s" -f ($off / 1024 + 1), $sw.Elapsed.TotalSeconds) }
        $seq++
    }

    $sp.Write([byte[]]@($EOT), 0, 1)
    $r = Wait-Reply $sp 3000 @($ACK, $NAK)
    if ($r -eq $NAK) { $sp.Write([byte[]]@($EOT), 0, 1); $r = Wait-Reply $sp 3000 @($ACK) }
    if ($r -ne $ACK) { throw 'EOT not acknowledged' }
    $null = Wait-Reply $sp 1000 @(0x43)

    # Empty packet 0 ends the batch
    if (-not (Send-Packet $sp (New-Packet 0 (New-Object byte[] 128)) 'end packet')) { throw 'end packet rejected' }
    Write-Output ("DONE: {0} B in {1:N1} s" -f $data.Length, $sw.Elapsed.TotalSeconds)
    Start-Sleep -Milliseconds 300
    $rest = $sp.ReadExisting(); if ($rest.Trim()) { Write-Output "<< $($rest.Trim())" }
} finally { $sp.Close() }




