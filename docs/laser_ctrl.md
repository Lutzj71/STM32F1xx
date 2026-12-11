# Płytka laser_ctrl – kontekst dla firmware

Spisane 2026-12-10 z projektu KiCad `C:\Users\LukaszJ\Documents\KiCad\laser_ctrl\` (ten sam komputer,
ILMMJ-BASEMENT). Stan: płytka zaprojektowana, ERC/DRC czyste, pliki do PCBWay gotowe, **niezamówiona / nieprzetestowana**.

## Po co jest

Mała płytka między płytą Creality V4.2.7 a głowicą laserową Creality. Robi dwie rzeczy:

1. **Bufor PWM 3,3 V → 5 V**: sygnał PWM z MCU (port BLTouch) przez 74AHCT1G125 na wejście PWM głowicy.
2. **Włączanie zasilania lasera**: przekaźnik Finder 34.51 (cewka 24 V) podaje +24 V na głowicę.
   Cewka wisi na wyjściu grzałki hotendu płyty (MOSFET na PA1), więc **wyjście grzałki działa jako
   enable lasera – zwykłe wł./wył., nie PWM.**

## Połączenia z płytą Creality V4.2.7

| Złącze laser_ctrl | Pin | Sygnał | Skąd na płycie Creality |
|---|---|---|---|
| J1 (śrubowe 5,08) | 1 / 2 | +24V / GND | zasilanie 24 V |
| J2 (śrubowe 5,08) | 1 / 2 | HEAT+ / HEAT− | wyjście grzałki hotendu (HEAT− przełączane MOSFET-em, bramka **PA1**) |
| J3 (JST XH 3-pin) | 1 | +5V | port BLTouch pin 2 (V) |
| J3 | 2 | PWM_IN | port BLTouch pin 5 (OUT) = **PB1** (nie PB0 – patrz niżej) |
| J3 | 3 | GND | port BLTouch pin 4 (G) |
| J4 (JST XH 3-pin) | 1 / 2 / 3 | +24V_LASER / GND / PWM_OUT (5 V) | do głowicy, kabel prosty |

Piny portu BLTouch 1 (G) i 3 (IN, PB0) nie są używane. Kolejność G-V-IN-G-OUT potwierdzona pomiarem
(2026-12-11) i zgodna ze schematem Creality 4.2.7. Schemat kabla:
https://claude.ai/artifact/Ka3D8qEj7a4vFdG3rB2uKq

## Obwód (z netlisty)

- PWM_IN → R1 100 Ω → wejście U1 (74AHCT1G125, OE na stałe do GND), R2 1 MΩ (w projekcie 10 kΩ) pull-down na wejściu
  (głowica wyłączona, gdy PB1 pływa, np. podczas startu/bootloadera).
- Wyjście U1 (5 V) → R3 47 Ω → PWM_OUT, R4 10 kΩ pull-down na wyjściu.
- +24V → F1 (PTC 1812L260/33) → styk COM przekaźnika K1 (pin 11) → NO (pin 14) → +24V_LASER.
- Cewka K1 między HEAT+ a HEAT−, D1 1N4148W jako dioda zwrotna.
- LED: D2 zielona +5V (R5 1 kΩ), D3 czerwona +24V_LASER (R6 10 kΩ), D4 żółta PWM_OUT (R7 2,2 kΩ).
- Polaryzacja: PWM nieodwrócony (wysoki na PB1 = laser świeci), U1 nie odwraca.

## Uruchomienie 2026-12-11: PWM jest na PB1, nie na PB0

**Pin 5 (OUT) złącza BLTouch to PB1, a pin 3 (IN) to PB0.** Nazwy IN/OUT są z punktu widzenia czujnika
BLTouch: IN to sygnał sterujący serwem (PB0), OUT to wyzwolenie czujnika, czyli wejście sondy (PB1).
Według schematu Creality 4.2.7 oba piny idą bezpośrednio do MCU, bez rezystorów szeregowych.
Wcześniejsze założenie „pin 5 OUT = PB0” było błędne.

Przebieg diagnozy:
- Przekaźnik działał od razu (M3 S0 → klik, D3 świeci), ale PWM nie dochodził do J4.
- Na pinie 5 przy S1000: 3,1 V bez obciążenia, 0,55 V z laser_ctrl i 0,55 V z samym 10 kΩ do masy.
  Wyglądało to jak rezystor szeregowy ok. 47 kΩ na płycie. W rzeczywistości był to **wewnętrzny pull-up
  wejścia sondy PB1** (ok. 40 kΩ). Pin 5 nie reagował na PWM, bo nie był połączony z PB0.
- Po zmianie R2 z 10 kΩ na 1 MΩ pull-up przeważył: na J4 było stale 4,7 V, także po `M5`. W raporcie
  pojawiło się `Pn:P`. Przy S500 i po `M5` stan był ten sam, więc pin 5 nie zależał od PB0.

Poprawka (firmware, droga B): PWM przeniesiony na **PB1 (TIM3_CH4)**, przełącznik `CREALITY_LASER_CTRL`,
sonda wyłączona (`PROBE_ENABLE=0`). Płytka i kabel bez zmian (pin 5 złącza → J3 pin 2), PB0 wolny.

R2 zostaje 1 MΩ. Przy bezpośrednim wyjściu push-pull wystarczyłoby też 10 kΩ. W projekcie KiCad
(`C:\Users\LukaszJ\Documents\KiCad\laser_ctrl\`) można wrócić do 10 kΩ albo wpisać 1 MΩ, tak jak jest na
zmontowanej płytce. Sitodruk „P5=PWM” jest poprawny.

Wyniki testu po zmianie (bez głowicy):
- `$32=0`, `M3 S500`: prostokąt 3,3 V / 5 kHz / 50 % na pinie 5, 5 V na J4 pin 3, D4 świeci.
- `M5`: 0 V, przekaźnik puszcza.
- `tools/sd/test_laser_pwm.nc` w trybie laserowym (`$32=1`): S100…S1000 dają średnio ok. 0,5…5 V,
  G0 i `M5` dają 0 V.
- **Postój `G4` po ruchu z `M3`: PWM zostaje na ostatniej mocy (5 V przy S1000).** W trybie M3 laser świeci
  także bez ruchu. Do wypalania używać **M4** (moc dynamiczna, 0 bez ruchu); M3 tylko świadomie, np. do
  ustawiania ostrości przy minimalnym S.

## Wymagania wobec firmware (grblHAL, env `CREALITY_V427_LASER`)

**Zrealizowane 2026-12-10, poprawione 2026-12-11:** mapa obsługuje laser_ctrl (PWM na PB1 przez TIM3_CH4, enable na PA1,
PC7 nieużywany). Opóźnienie po włączeniu: `$394` przyjmuje tylko 0 albo 500–20000 ms. Zmiany po stronie
panelu opisuje `docs/panel_laser_ctrl.md`. Tabela poniżej pokazuje stan sprzed zmian.

Mapa `boards/creality_v4.2.x_map.h` w stanie na commit 45bd4d2 **nie pasowała**:

| Funkcja | Teraz | Potrzebne dla laser_ctrl |
|---|---|---|
| Spindle PWM | PA1 (AUXOUTPUT0, TIM5_CH2) | **PB0** (port BLTouch OUT; TIM3_CH3 – do potwierdzenia w driverze) |
| Spindle enable | PC7 (AUXOUTPUT2 – detekcja SD!) | **PA1** (MOSFET grzałki → przekaźnik), wyjście cyfrowe |

Dodatkowo:
- PA1 jako enable: aktywny stan wysoki na bramce MOSFET-a = przekaźnik zwiera = +24 V na głowicy.
  Sprawdzić polaryzację wyjścia (CLAUDE.md wspomina open-drain/pull-up na PA1) – `$4`/odpowiednik dla enable.
- PWM (było PB0, jest PB1): wyjście push-pull, polaryzacja nieodwrócona (`$16=0`), częstotliwość jak dotąd 5 kHz,
  max S = 1000. Przy S=0 / M5 PWM ma być stale niski.
- M3/M4 → enable (przekaźnik) + PWM; M5 → oba wyłączone. Laser mode (`$32=1`) bez zmian.
- Przekaźnik ma bezwładność ~10 ms: przy M4 (dynamic power) enable powinien zostać włączony przez
  cały program, a nie przełączany na każdym ruchu G0/G1. Rozważyć opóźnienie po włączeniu (np. G4 P0.05
  w nagłówku G-code albo `SPINDLE_ON_DELAY`/odpowiednik w grblHAL).
- PB1 nie może być używany przez inne funkcje – sonda wyłączona (`PROBE_ENABLE=0`).
- Nie używać PC7 jako enable (konflikt z detekcją karty SD).

## Test po wgraniu (bez głowicy na J4)

1. Po włączeniu: D2 (zielona) świeci, D3 i D4 zgaszone, przekaźnik puszczony.
2. `M3 S0` → klik przekaźnika, D3 świeci, D4 zgaszona.
3. `M3 S500` → D4 świeci; na J4 pin 3 ok. 2,5 V średnio (5 V PWM 5 kHz, oscyloskopem: 50 %).
4. `M5` → przekaźnik puszcza, D3 i D4 gasną.
5. Reset/restart płyty → laser nie może się włączyć na chwilę podczas startu.
