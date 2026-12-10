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
| J3 | 2 | PWM_IN | port BLTouch pin 5 (OUT) = **PB0** |
| J3 | 3 | GND | port BLTouch pin 4 (G) |
| J4 (JST XH 3-pin) | 1 / 2 / 3 | +24V_LASER / GND / PWM_OUT (5 V) | do głowicy, kabel prosty |

Piny portu BLTouch 1 (G) i 3 (IN, PB1) nie są używane. Kolejność portu G-V-IN-G-OUT przyjęta z typowego
układu 4.2.2/4.2.7 – do sprawdzenia miernikiem na tej płycie. Schemat kabla:
https://claude.ai/artifact/Ka3D8qEj7a4vFdG3rB2uKq

## Obwód (z netlisty)

- PWM_IN → R1 100 Ω → wejście U1 (74AHCT1G125, OE na stałe do GND), R2 10 kΩ pull-down na wejściu
  (głowica wyłączona, gdy PB0 pływa, np. podczas startu/bootloadera).
- Wyjście U1 (5 V) → R3 47 Ω → PWM_OUT, R4 10 kΩ pull-down na wyjściu.
- +24V → F1 (PTC 1812L260/33) → styk COM przekaźnika K1 (pin 11) → NO (pin 14) → +24V_LASER.
- Cewka K1 między HEAT+ a HEAT−, D1 1N4148W jako dioda zwrotna.
- LED: D2 zielona +5V (R5 1 kΩ), D3 czerwona +24V_LASER (R6 10 kΩ), D4 żółta PWM_OUT (R7 2,2 kΩ).
- Polaryzacja: PWM nieodwrócony (wysoki na PB0 = laser świeci), U1 nie odwraca.

## Wymagania wobec firmware (grblHAL, env `CREALITY_V427_LASER`)

**Zrealizowane 2026-12-10:** mapa obsługuje laser_ctrl (PWM na PB0 przez TIM1_CH2N, enable na PA1,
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
- PB0 jako PWM: wyjście push-pull, polaryzacja nieodwrócona (`$16=0`), częstotliwość jak dotąd 5 kHz,
  max S = 1000. Przy S=0 / M5 PWM ma być stale niski.
- M3/M4 → enable (przekaźnik) + PWM; M5 → oba wyłączone. Laser mode (`$32=1`) bez zmian.
- Przekaźnik ma bezwładność ~10 ms: przy M4 (dynamic power) enable powinien zostać włączony przez
  cały program, a nie przełączany na każdym ruchu G0/G1. Rozważyć opóźnienie po włączeniu (np. G4 P0.05
  w nagłówku G-code albo `SPINDLE_ON_DELAY`/odpowiednik w grblHAL).
- PB0 nie może być używany przez inne funkcje (servo/probe BLTouch) – w obecnej mapie PB0 nie występuje.
- Nie używać PC7 jako enable (konflikt z detekcją karty SD).

## Test po wgraniu (bez głowicy na J4)

1. Po włączeniu: D2 (zielona) świeci, D3 i D4 zgaszone, przekaźnik puszczony.
2. `M3 S0` → klik przekaźnika, D3 świeci, D4 zgaszona.
3. `M3 S500` → D4 świeci; na J4 pin 3 ok. 2,5 V średnio (5 V PWM 5 kHz, oscyloskopem: 50 %).
4. `M5` → przekaźnik puszcza, D3 i D4 gasną.
5. Reset/restart płyty → laser nie może się włączyć na chwilę podczas startu.
