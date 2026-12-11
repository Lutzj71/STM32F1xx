; Test PWM lasera: plytka laser_ctrl + Creality V4.2.7 (grblHAL, PWM na PB1, przekaznik na PA1).
; GLOWICA NIE POWINNA BYC PODLACZONA DO J4. Multimetr (DC) albo oscyloskop: J4 pin 3 (PWM_OUT) - J4 pin 2 (GND).
; Wymaga $32=1 (tryb laserowy), $30=1000. Ruch wzgledny (G91): potrzeba 100 mm wolnego w +X.
; Kazdy odcinek: 20 mm z F300 = ok. 4 s, ruch jednostajny - czas na odczyt.
;
;  odcinek  moc     srednie napiecie na J4 pin 3   oscyloskop (5 kHz, okres 200 us)
;  1        S100    ok. 0,5 V                     impuls 20 us
;  2        S250    ok. 1,25 V                    impuls 50 us
;  3        S500    ok. 2,5 V                     impuls 100 us
;  4        S750    ok. 3,75 V                    impuls 150 us
;  5        S1000   ok. 5 V                       stale 5 V
;  postoj   G4 P2   do sprawdzenia: 0 V albo 5 V (zachowanie M3 bez ruchu)
;  powrot   G0      0 V (laser wylaczony na G0)
;  koniec   M5      0 V, przekaznik puszcza, D3 gasnie

G21
G91
M3 S0          ; przekaznik: klik, D3 swieci; PWM 0
G4 P0.5        ; czas na zadzialanie przekaznika
G1 X20 F300 S100
G1 X20 S250
G1 X20 S500
G1 X20 S750
G1 X20 S1000
G4 P2          ; postoj 2 s: sprawdzic, czy PWM gasnie bez ruchu (0 V) czy zostaje S1000 (5 V)
G0 X-100       ; powrot, laser wylaczony
M5             ; przekaznik puszcza
G90
