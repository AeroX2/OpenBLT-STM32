"""Pull the OpenBLT library + STM32G4 port into the build directly from the ../openblt submodule.

Rationale: keep the moteus bootloader a near-verbatim mirror of upstream Feaser OpenBLT, with
no copies of openblt/Target/Source/** living in this project (which would inevitably drift).
The only files in this project are the ones a Feaser demo would carry (main.c, blt_conf.h,
hooks.c, led.c, led.h, flash_layout.c, stm32g4xx_hal_conf.h, linker script).

This script:
  - Adds ../openblt/Target/Source and ../openblt/Target/Source/ARMCM4_STM32G4 to CPPPATH so the
    openblt headers (boot.h, com.h, flash.h, ...) resolve.
  - Calls env.BuildSources() to compile *.c under those two directories plus the GCC subport
    (cpu_comp.c). Feature-disabled translation units (e.g. mb.c, net.c when Modbus / ENET are
    off in blt_conf.h) compile to empty objects — same behaviour as upstream's wildcard make.
"""

from __future__ import annotations

import os

Import("env")  # type: ignore[name-defined]

_PROJECT_DIR = env["PROJECT_DIR"]  # type: ignore[name-defined]
_OPENBLT_SRC = os.path.abspath(os.path.join(_PROJECT_DIR, "..", "openblt", "Target", "Source"))
_OPENBLT_G4 = os.path.join(_OPENBLT_SRC, "ARMCM4_STM32G4")
_OPENBLT_G4_GCC = os.path.join(_OPENBLT_G4, "GCC")

if not os.path.isdir(_OPENBLT_SRC):
    raise SystemExit(
        f"build.py: openblt submodule missing at {_OPENBLT_SRC}.\n"
        "Run `git submodule update --init` in the repo root."
    )

# Per-board CAN ids are derived from the same shared header the moteus application uses, so
# the bootloader and app always agree (see src/board_can_id.c and src/blt_conf.h).
_FIRMWARE_INC = os.path.abspath(os.path.join(_PROJECT_DIR, "..", "firmware", "include"))
if not os.path.isfile(os.path.join(_FIRMWARE_INC, "moteus_can_id.h")):
    raise SystemExit(
        f"build.py: shared header moteus_can_id.h missing in {_FIRMWARE_INC}.\n"
        "The bootloader derives its per-board CAN ids from ../firmware/include/moteus_can_id.h "
        "(checked out as a sibling of this project in moteus-controller)."
    )

env.Append(CPPPATH=[_OPENBLT_SRC, _OPENBLT_G4, _FIRMWARE_INC])  # type: ignore[name-defined]

env.BuildSources(  # type: ignore[name-defined]
    os.path.join("$BUILD_DIR", "openblt"),
    _OPENBLT_SRC,
    src_filter=["+<*.c>"],
)
env.BuildSources(  # type: ignore[name-defined]
    os.path.join("$BUILD_DIR", "openblt_armg4"),
    _OPENBLT_G4,
    src_filter=["+<*.c>"],
)
env.BuildSources(  # type: ignore[name-defined]
    os.path.join("$BUILD_DIR", "openblt_armg4_gcc"),
    _OPENBLT_G4_GCC,
    src_filter=["+<*.c>"],
)
