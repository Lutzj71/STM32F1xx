# Aktualizacja firmware płyty z panelu – wymagania dla grblHAL

Spisane 2026-12-11 w sesji panelu (`..\guition_panel`). Ten dokument opisuje, co trzeba zmienić w grblHAL.
Część po stronie panelu zostanie zrobiona później, w repozytorium panelu.

## Cel

Panel (ESP32-P4, łącze UART z USART3 płyty, 115200, MPG) ma wgrywać nowy firmware płyty bez wyjmowania karty
i bez komputera. Sposób: **przez kartę SD płyty i bootloader Creality**.

1. Panel wysyła `firmware.bin` protokołem YMODEM po obecnym łączu. Płyta zapisuje plik na swojej karcie SD.
2. Panel wysyła `$REBOOT`.
3. Po resecie bootloader Creality (0x08000000–0x08007000) znajduje nowy plik `.bin` na karcie i wgrywa go.

Bootloader zostaje nietknięty. Po nieudanej aktualizacji płytę zawsze da się odzyskać ręcznie, kartą SD,
tak jak teraz.

## Wymagania wobec grblHAL (env `CREALITY_V427_LASER`)

1. **Karta SD przez SDIO.** Gniazdo SD w Creality V4.2.7 jest podłączone do SDIO: PC8–PC11 (D0–D3), PC12 (CK),
   PD2 (CMD), wykrywanie karty na PC7. Ten port grblHAL obsługuje karty SD tylko przez SPI (`SD_CS_PORT`,
   `Src/diskio.c`). Potrzebny jest sterownik dysku FatFs dla SDIO, np. na `HAL_SD_*` z STM32CubeF1, w trybie
   polling, 4 bity albo 1 bit. Do sprawdzenia: czy SDIO nie koliduje z czymś w mapie pinów wariantu laserowego.
   PC7 jest już opisane jako „SD detect, nie używać jako wyjścia”.
2. **Wtyczka `sdcard` z YMODEM** (`sdcard/ymodem.c`, `SDCARD_ENABLE` w wersji z wysyłaniem plików). Wystarczy
   zapis do katalogu głównego. Wykonywanie G-code z karty płyty nie jest potrzebne, ale nie przeszkadza.
   Wysyłanie YMODEM musi działać na strumieniu MPG (USART3), bo panel jest podłączony właśnie tam.
3. **`$REBOOT`.** Rdzeń ma tę komendę (`grbl/system.c`), ale `Src/driver.c` nie ustawia `hal.reboot`. Potrzebny jest
   pełny reset układu (`NVIC_SystemReset()`), żeby wystartował bootloader Creality.
4. **Usuwanie plików** (`$F` albo odpowiednik we wtyczce `sdcard`), żeby panel mógł skasować stare pliki `.bin`.
   Opcjonalne, jeśli ustalenia z punktu 5 pozwolą bez tego.
5. **Ustalić zachowanie bootloadera Creality** i opisać je w tym pliku:
   - według notatek wgrywa plik tylko pod nową nazwą. Czy dotyczy to dowolnej nazwy `*.bin`, czy tylko
     `firmware*.bin`?
   - co robi przy kilku plikach `.bin` na karcie?
   - czy zmienia nazwę pliku po wgraniu (np. na `.CUR`)?
6. **Rozmiar.** Obsługa SD z FatFs to szacunkowo 20–30 KB. Flash aplikacji: 256 KB − 28 KB bootloadera − 4 KB
   ustawień = 224 KB. Do potwierdzenia buildem.

## Test akceptacyjny (z komputera, przed pracą po stronie panelu)

1. Karta SD w płycie. Wysłanie `firmware.bin` przez YMODEM z terminala (np. `sx --ymodem` albo program obsługujący
   YMODEM) na port płyty, w trybie MPG albo na USART3. Plik pojawia się na karcie pod unikalną nazwą.
2. `$REBOOT`: płyta restartuje się, bootloader wgrywa nowy plik, płyta startuje z nowym firmware (`$I` pokazuje
   nową datę kompilacji).
3. Ustawienia `$$` zostają zachowane (osobny obszar flasha pod 0x0803F000).

## Czego panel będzie potrzebował (do opisania w odpowiedzi)

- dokładnej sekwencji komend: przejście do odbioru YMODEM (np. `$FU`?), nazwa pliku w pakiecie 0, potwierdzenia,
  koniec transmisji;
- czy odbiór YMODEM jest możliwy w trybie MPG i w stanie Alarm (po starcie płyty bez bazowania);
- zasady nazywania plików i sprzątania na karcie (punkty 4 i 5);
- czasu pracy bootloadera, żeby panel wiedział, kiedy spodziewać się ponownego startu płyty.

## Inne sprawy dla tej sesji

- **Ustawienia domyślne z kopii panelu:** w `platformio.ini` (env `CREALITY_V427_LASER`) sesja panelu
  2026-12-11 zastąpiła blok „Defaults carried over from the old grbl 1.1h” wartościami z kopii `$$` zrobionej
  przez panel (`grbl_settings.txt`). Decyzje użytkownika (2026-12-11):
  - `$5=7`, a nie 3 z kopii: otwarte wejście Z-min odwrócone, bez fałszywego `Pn:Z`;
  - `$100=1619` kr/mm dla X przy `$101=100` dla Y – potwierdzone przez użytkownika (2026-12-11), poprawne;
  - `$22=1` jak w kopii (decyzja 2026-12-16; wcześniej na chwilę 13, co wymusza `$H` przed aktualizacją z panelu).
- **`$720` (szybkość portu MPG)** w kopii ma wartość 0 = 38400, choć łącze działa na 115200. Nie wpisano tego
  jako wartości domyślnej. Warto sprawdzić, czy `$720` w ogóle działa na tym porcie (`stream_mpg_set_baud`)
  i skąd wzięło się 0. Panel nie wysyła `$720` przy przywracaniu ustawień.

## Wyniki po stronie grblHAL (2026-12-11, test z komputera przeszedł)

Zrobione w env `CREALITY_V427_LASER` i sprawdzone na płycie przez USART1 (COM19). Wynik: 6 aktualizacji
przez YMODEM + `$REBOOT`, za każdym razem nowy firmware wystartował; od przeniesienia ustawień pod 0x0807E000
zostają one przy aktualizacji (sprawdzone znacznikiem `$1=26`).

### Co jest w firmware

- **Karta SD na SDIO** (`Src/diskio_sdio.c`): magistrala 1-bitowa, PC8 = D0, PC12 = CK, PD2 = CMD,
  PC9–PC11 jako wejścia z podciągnięciem, zegar 2 MHz, polling. Zapis 1 KB trwa ok. 6 ms. Wykrywanie karty (PC7)
  nie jest czytane. Karta montuje się przy starcie (`$650=1`, domyślne), ręcznie `$FM`. W raporcie `SD:1`
  oznacza zamontowaną kartę.
- **Wtyczka `sdcard` z YMODEM** (`SDCARD_ENABLE=2`, FatFs z zapisem). `$I` pokazuje w `NEWOPT` `REBOOT`, `YM`
  i `SD`.
- **`$REBOOT`**: `hal.reboot` = `NVIC_SystemReset()`. Przed resetem płyta wysyła
  `[MSG:Warning: Rebooting controller, communication may be lost]`, bez `ok`.
- **Usuwanie**: `$FD=/nazwa.bin` → `ok`, a `error:89`, gdy pliku nie ma.
- **Znacznik builda**: `$I` zawiera `[DRIVER OPTIONS:BUILD=RRRR-MM-DD GG:MM:SS]` (czas budowania, ustawiany
  przez `tools/build_stamp.py`). Panel porównuje go przed i po aktualizacji.
- **Ustawienia przeniesione pod 0x0807E000** (skrypt linkera `STM32F103RETX_CREALITY_FLASH.ld`), patrz niżej.
  Pierwszy start firmware z tym układem przywraca ustawienia domyślne (`error:7`); kolejne aktualizacje już ich
  nie ruszają.
- **Podciągnięcie na RX USART3 (PB11)**: przy odłączonym panelu wejście łapało zakłócenia jako znaki czasu
  rzeczywistego (płyta startowała w `Hold`, `Ov:` zmieniało się samo).

### Sekwencja aktualizacji dla panelu

1. Stan `Idle`. Usuń stare pliki `.bin` z katalogu głównego: `$FD=/<stara>.bin` (patrz zasady bootloadera).
   Listę plików daje `$F+` (wszystkie pliki, z podkatalogami – na karcie z tysiącami plików trwa to długo;
   `$F` pokazuje tylko pliki G-code, bez `.bin`).
2. Wyślij pakiet 0 **od razu**, bez czekania na `'C'` (płyta go nie wysyła na początku):
   `SOH 00 FF` + 128 B `"nazwa.bin\0<rozmiar dziesiętnie>\0"` dopełnione zerami + CRC16 (CCITT/XMODEM,
   init 0, starszy bajt pierwszy). Przechwycenie działa na aktywnym strumieniu (`hal.stream`), więc w trybie MPG
   na USART3.
3. Odpowiedzi płyty: pakiet 0 → `ACK` `'C'`; pakiet danych (`STX`, 1024 B, numery od 1, zawijane mod 256) →
   `ACK`; zły CRC/numer → `NAK` (po ciszy 1 s); błąd otwarcia/zapisu pliku → `CAN CAN`. Ostatni pakiet
   dopełnij `0x1A` – płyta przycina plik do rozmiaru z pakietu 0.
4. Po ostatnim pakiecie `EOT` → `ACK` `'C'`; potem pusty pakiet 0 (`SOH 00 FF` + 128 × `0x00` + CRC) → `ACK`.
5. `$REBOOT`. Bootloader wgrywa plik: **ok. 12,6 s** od `$REBOOT` do komunikatu startowego
   `GrblHAL 1.1f ['$' or '$HELP' for help]`. Zwykły restart bez nowego pliku: ok. 0,15 s.
6. `$I` → sprawdź nowe `BUILD=`.

Pomiar z komputera (115200, USART1): 211 KB w 25 s, ok. 110 ms na pakiet 1 KB.

**Limity czasu płyty:** 1 s ciszy (licząc od ostatniego odebranego znaku) → `NAK` i oczekiwanie na pakiet od nowa;
po 11 błędach płyta kończy odbiór bez komunikatu. Soft reset (`0x18`) w trakcie przerywa odbiór (`CAN CAN`).
Na czas transferu panel nie może wysyłać nic innego (`?`, `0x87`, inne znaki czasu rzeczywistego).

**Przerwany transfer zostawia plik** (sprawdzone: po 3 pakietach i `CAN CAN` na karcie został niepełny
`tst4.bin`). Panel musi go usunąć przez `$FD` przed ponowną próbą – bootloader mógłby wziąć go za firmware.

**Stan Alarm:** z kodu wynika, że odbiór działa w każdym stanie (przechwycenie w obsłudze znaków czasu
rzeczywistego, pętla w `on_execute_realtime`); `$FD` i `$F+` wymagają jednak `Idle`. Nie sprawdzone na płycie
(bez ruchu osiami nie dało się wywołać alarmu) – do sprawdzenia razem z panelem. Na USART3 (tryb MPG) też nie
sprawdzone – pierwszy test panelu.

### Bootloader Creality (V4.2.7) – ustalone testami

- Przy dwóch plikach `.bin` (już wgrany pierwszy w katalogu + nowy) nowy nie został wgrany; po usunięciu
  starego – został. Wygląda na to, że bierze **tylko pierwszy `*.bin`** w katalogu głównym, ale nie jest to pewne:
  przy tamtych próbach płyta była zasilana z USB i „power cycle” mógł jej nie zresetować. Tak czy inaczej:
  przed wysłaniem nowego pliku panel usuwa wszystkie stare `.bin` – z jednym plikiem działało za każdym razem.
- Nazwa dowolna (działały `fw_1211b.bin`, `LASER01.BIN`, `fw1555.bin`). Pliku **nie zmienia** po wgraniu (zostaje
  `.bin`). Ten sam plik nie jest wgrywany drugi raz, o ile ustawienia nie zostaną zapisane w obszarze bootloadera.
- Zapis „ostatnio wgrany plik” trzyma w **ostatnich 4 KB flasha** (0x0807F000–0x0807FFFF): gdy były tam ustawienia
  grblHAL, każdy zapis `$x=` powodował ponowne wgranie tego samego pliku przy następnym starcie.
- Przy dużym pliku kasuje flash poza jego końcem: obraz 211 KB skasował ustawienia pod 0x0803F000 (obraz 176 KB
  nie). Stąd przeniesienie ustawień pod 0x0807E000.
- Wgrywanie trwa ok. 12,5 s (211 KB). Sprawdza kartę po każdym resecie, także programowym (`$REBOOT`).
- Kolejna nazwa pliku: najprościej z datą/godziną, np. `fw<MMDDHHMM>.bin`; ważne, żeby była inna niż nazwa
  ostatnio wgranego.

### Inne

- `$5`, `$100`, `$22`: płyta po zmianie układu flasha ma ustawienia domyślne z `platformio.ini` (`$5=7`,
  `$100=1619`, `$22=1`, `$650=1`), potwierdzone przez użytkownika.
- `$720` po przywróceniu ustawień domyślnych = 1; nie badane.
- Ustawienia trzeba będzie odtworzyć z kopii panelu, jeśli różnią się od domyślnych (przesunięcia `G92`/WCO
  też zostały wyzerowane).

### Aktualizacja z panelu przez stronę www – sprawdzona (2026-12-16)

Panel (`http://192.168.0.199/`, sekcja „Firmware płyty”): wybór pliku → POST `/board` → panel usuwa stare `.bin`,
wysyła YMODEM po USART3 (ok. 20 s), `$REBOOT`, bootloader wgrywa (ok. 12 s), panel porównuje `BUILD=`. Trzy
aktualizacje z rzędu przeszły, ustawienia płyty zostają. Warunki panelu: płyta w stanie `Idle`, sterowanie z panelu
(`mpg:1`), karta SD w płycie.

- **Poprawka w rdzeniu** (`patches/grbl-mpg-rt-handler.patch`, patrz `patches/README.md`): w trybie MPG
  `hal.stream.set_enqueue_rt_handler` wskazywał nieaktywny USART1, więc wtyczka YMODEM nie widziała bajtów z USART3.
  Bez niej aktualizacja z panelu nie działa, mimo że z USB (USART1) działała od początku. Po zmianie rdzenia/submodułu
  nałożyć łatkę ponownie.
- Wcześniejsze próby z poprawką, ale bez skutku (3 próby 13:45–14:10), pozostały niewyjaśnione po stronie płyty: log
  panelu nie pokazywał żadnego bajtu po pakiecie 0. Po zrestartowaniu płyty i przełączeniu sterowania przeszło od razu;
  kod płyty między próbami się nie zmienił (poza tymczasową diagnostyką, już usuniętą).
- **Przy `$22=13` aktualizacja wymaga bazowania** (nie dotyczy `$22=1`, wybranego 2026-12-16): po restarcie płyta jest w Alarmie 11, `$X` daje `error:46`,
  a `$FD` i panel wymagają `Idle`. Alternatywa: `$22=77` (z bitem „override locks”, `$X` działa).
- Pole `[DRIVER OPTIONS:BUILD=…]` z `$I` panel czyta jako „Wersja przed/po”.
