# Zmiana sterowania zasilaniem lasera – kontekst dla firmware panelu (`guition_panel`)

Spisane 2026-12-10 w sesji grblHAL (`..\STM32F1xx`, gałąź `creality-v427-laser`). Sprzęt: płytka
laser_ctrl, opis w `..\STM32F1xx\docs\laser_ctrl.md`.

## Co się zmieniło w grblHAL

| | Do 2026-12-10 (commit b9303e0) | Teraz |
|---|---|---|
| PWM lasera | PB0 (zakładany pin 5 BL_T) | PB1 = pin 5 (OUT) złącza BL_T (2026-12-11) |
| Przekaźnik zasilania głowicy (wyjście NOZ, PA1) | port pomocniczy P0: `M64 P0` / `M65 P0` | **spindle enable**: `M3`/`M4` włącza, `M5` wyłącza |
| Port pomocniczy P0 | jest | **nie ma**. `M64 P0` / `M65 P0` kończą się błędem |

Przekaźnik (Finder 34.51, cewka 24 V) ma ok. 10 ms bezwładności. Przetestowane na płycie 2026-12-11 (bez głowicy):
przekaźnik i PWM działają. W trybie laserowym `M3` świeci także na postoju (`G4` po ruchu), `M4` nie.

## Co trzeba zmienić w panelu

1. **`main/ui_main.c`: przełącznik „Zasilanie”** (`RELAY_ON_CMD` / `RELAY_OFF_CMD`, `relay_cb`, `s_relay_on`).
   - `M64 P0` / `M65 P0` już nie działają. Do wyboru:
     - (a) usunąć przełącznik, bo przekaźnik i tak włącza się z `M3`/`M4` w zadaniu, a wyłącza z `M5`;
     - (b) zostawić go do ręcznego włączania: wł. = `M3 S0`, wył. = `M5`. W trybie laserowym (`$32=1`)
       `M3 S0` nie świeci, tylko zwiera przekaźnik.
   - Stan nie musi już być pamiętany po stronie panelu. Raport statusu niesie go w polu `A:`:
     `A:S` (lub `A:C`) oznacza włączone wrzeciono, czyli zwarty przekaźnik; brak pola `A:` oznacza wyłączone.
     `grbl_link.c` już czyta `A:` do `laser_on`, więc przełącznik może pokazywać ten stan.
   - Uwaga: `laser_on` (`A:S`) oznacza teraz „przekaźnik zwarty, głowica zasilona”, a nie „laser świeci”.
     Przy `M3 S0` jest `A:S`, choć wiązka jest wyłączona. Etykieta „Laser włączony” w wierszu lasera
     powinna to rozróżniać, np. po `S` z pola `FS:` w raporcie.
2. **`main/ui_jog.c`: impuls testowy** (`M3 S10` … `G4` … `M5`).
   - `M3` włącza teraz też przekaźnik. Pierwsze ok. 10 ms impulsu głowica nie ma zasilania, więc krótki
     impuls będzie słabszy niż zadany. Wystarczy wydłużyć `G4` o 0,05 s albo wysłać przed nim `M3 S0` + `G4 P0.05`.
   - `M5` na końcu wyłącza też przekaźnik. To dobrze, bo nic nie zostaje pod napięciem.
3. **Strumieniowanie zadania z karty.** Zadanie z `M3`/`M4` na początku i `M5` na końcu samo włącza
   i wyłącza zasilanie głowicy. Pierwsze wypalanie zaczyna się ok. 10 ms po zwarciu przekaźnika.
   Rozwiązaniem jest `G4 P0.05` w nagłówku G-code albo `$394=500` w grblHAL, czyli 0,5 s opóźnienia po
   każdym `M3`/`M4`. `$394` nie przyjmuje wartości poniżej 500 ms. Panel może też wstawiać `G4 P0.05`
   po pierwszym `M3`/`M4` w strumieniu. To jest decyzja do podjęcia.
4. **`CLAUDE.md` i `README.md` panelu**: usunąć opis `M64 P0`/`M65 P0` (CLAUDE.md, sekcja „Niesprawdzone”,
   punkt „Laser (2026-11-23)”).

## Test po wgraniu obu firmware (bez głowicy na J4 laser_ctrl)

1. Przełącznik „Zasilanie” albo `M3 S0`: klik przekaźnika, czerwona LED D3 na laser_ctrl świeci,
   raport ma `A:S`.
2. `M5`: przekaźnik puszcza, D3 gaśnie, w raporcie nie ma `A:`.
3. Impuls testowy z ekranu Jog: przekaźnik klika, żółta LED D4 błyska, na końcu przekaźnik puszcza.
