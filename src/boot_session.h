#pragma once

/* Board bootloader release, independent of the upstream OpenBLT core version. */
#define BOARD_BOOT_VERSION "1.0.2"
#define BOOT_SESSION_IDLE_MS 15000u

void BootSessionTask(void);
