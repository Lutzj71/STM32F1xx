## grblHAL driver for STM32F1xx processors

This driver can be built with the [Web Builder](http://svn.io-engineering.com:8080/?driver=STM32F1xx).

### Gałąź `creality-v427-laser` – wypalarka laserowa na płycie Creality V4.2.7

Ta gałąź to port pod wypalarkę laserową 2‑osiową (X, Y) na płycie **Creality V4.2.7** (STM32F103RET6, 512 KB flash).
Środowisko PlatformIO: `CREALITY_V427_LASER`, mapa pinów: [boards/creality_v4.2.x_map.h](boards/creality_v4.2.x_map.h).
Kontekst projektu: [CLAUDE.md](CLAUDE.md).

- **Komunikacja:** UART (USART1, PA9/PA10), bez USB CDC. Panel dotykowy (ESP32‑P4) na USART3 (PB10/PB11, złącze LCD płyty) w trybie MPG (`MPG_ENABLE=2`), przełączanie znakiem 0x8B.
- **Laser:** PWM na PB1 (pin 5 OUT złącza BL_T, TIM3_CH4) przez bufor 5 V; M3/M4 włącza przekaźnik 24 V na PA1 (wyjście NOZ), M5 wyłącza. Do wypalania używać `M4` (M3 świeci też na postoju). Szczegóły: [docs/laser_ctrl.md](docs/laser_ctrl.md).
- **Karta SD na SDIO** (1 bit: PC8, PC12, PD2; sterownik [Src/diskio_sdio.c](Src/diskio_sdio.c)), wtyczka `sdcard` z YMODEM, polecenia `$REBOOT` i `$FD`.
- **Aktualizacja firmware:** bootloader Creality (0x08000000–0x08007000) wgrywa jedyny plik `*.bin` z karty SD po resecie. Z komputera: `tools/ymodem_send.ps1` + `$REBOOT`; z panelu przez stronę www. Opis: [docs/panel_board_update.md](docs/panel_board_update.md).
- **Ustawienia (NVS)** leżą pod 0x0807E000 ([STM32F103RETX_CREALITY_FLASH.ld](STM32F103RETX_CREALITY_FLASH.ld)), poza obszarem kasowanym przez bootloader.
- **Wersja:** `$I` pokazuje czas budowania w `[DRIVER OPTIONS:BUILD=...]` ([tools/build_stamp.py](tools/build_stamp.py)).
- **Łatka rdzenia:** aktualizacja z panelu (USART3/MPG) wymaga [patches/grbl-mpg-rt-handler.patch](patches/grbl-mpg-rt-handler.patch) w submodule `grbl`, zob. [patches/README.md](patches/README.md).
- **Ustawienia domyślne** wynikają z maszyny: tryb laserowy, bazowanie X potem Y, `$22=1`, `$5=7`, max S = 1000, PWM 5 kHz, `$100=1619`, `$101=100` (patrz `platformio.ini`).

Wgranie przez ST‑Link: `.pio/build/CREALITY_V427_LASER/firmware.bin` pod adres 0x08007000.

2025-05-22: Support for 128K F103s is frozen at [commit 58a1c1](https://github.com/grblHAL/STM32F1xx/commit/e58a1c1d6985982b4f7c3434a1f20b186f23fc7e) due to lack of memory. Source code can be found [here](https://github.com/grblHAL/STM32F1xx/releases/tag/20250514).

2025-01-17: Builds > 20250116 removes support for advanced gcodes from the 128K \*pills to save some flash,  `G5`, `G5.1` and all canned cycles are the main ones.

2021-08-08: Added support for F103RC variant that has more flash and RAM, added board map for [BTT SKR MINI E3 V2.0](https://www.bigtree-tech.com/products/bigtreetech-skr-mini-e3-v2-0-32-bit-control-board-integrated-tmc2209-uart-for-ender-3.html) which has this processor and uses TMC2209 drivers in UART mode.

> [!NOTE]
>  [STM32F3xx Blackpill](../STM32F3xx/README.md) can often be used as a drop-in replacement of STM32F103 based \*pills.

Loosely based on code from robomechs [6-AXIS-USBCNC-GRBL](https://github.com/robomechs/6-AXIS-USBCNC-GRBL) port, updated for [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.htm) and the latest STM HAL drivers where appropriate.

See the Wiki-page for [compiling grblHAL](https://github.com/grblHAL/core/wiki/Compiling-GrblHAL) for instructions for how to import the project, configure the driver and compile.

Available driver options can be found [here](Inc/my_machine.h).

> [!NOTE]
>  (Does not apply to the Creality V4.2.7 laser build, which uses SDIO.) The SD card plugin requires the SPI1 port to be remapped, disabling the JTAG/SWJ programming interfaces. This will be done on the first mount operation (via a `$FM` system command) causing the processor to hang. A power cycle is then required to get it working again.

To reenable programming a special system command, `$PGM`, can be used - issue this followed by a hard reset or power cycle to do so.

---
2025-10-06
