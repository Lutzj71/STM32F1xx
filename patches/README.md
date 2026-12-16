# Patches for submodules

The `grbl` folder is the upstream grblHAL core (submodule). Local changes that are not in upstream are kept
here and must be applied after a fresh clone or a submodule update:

    git -C grbl apply ../patches/grbl-mpg-rt-handler.patch

- `grbl-mpg-rt-handler.patch` – in MPG mode `hal.stream.set_enqueue_rt_handler` must point at the MPG port.
  Without it the YMODEM upload (sdcard plugin) redirects realtime character handling on the wrong UART and a
  firmware update sent from the touch panel (USART3) is not received. Found 2026-12-16, verified with updates
  from the panel (`docs/panel_board_update.md`).
