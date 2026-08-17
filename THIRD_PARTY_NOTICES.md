# Third-Party Notices

This project is licensed under the **0BSD** license (see [LICENSE](LICENSE)).
The following third-party components are subject to their own licenses and are
**not** covered by 0BSD.

## Build-time dependencies (linked into firmware)

These are fetched separately at build time (`PICO_SDK_PATH`, `FREERTOS_KERNEL_PATH`).

| Component | License | Source |
|-----------|---------|--------|
| Raspberry Pi Pico SDK | BSD-3-Clause | https://github.com/raspberrypi/pico-sdk |
| FreeRTOS Kernel | MIT | https://github.com/raspberrypi/FreeRTOS-Kernel |
| FreeRTOS RP2350 ARM port | BSD-3-Clause | `FreeRTOS-Kernel/portable/ThirdParty/GCC/RP2350_ARM_NTZ/` |
| newlib (ARM toolchain) | GPL-2.0-or-later with runtime exception | Bundled with `arm-none-eabi-gcc` |

When distributing compiled firmware (`.uf2`, `.bin`, `.elf`), include the
copyright and license notices for Pico SDK and FreeRTOS as required by their
respective licenses.

## Files in this repository under other licenses

| File | License | Notes |
|------|---------|-------|
| [pico_sdk_import.cmake](pico_sdk_import.cmake) | BSD-3-Clause | Copyright Raspberry Pi (Trading) Ltd.; do not remove header |
| [FreeRTOS_Kernel_import.cmake](FreeRTOS_Kernel_import.cmake) | BSD-3-Clause | Raspberry Pi / FreeRTOS ecosystem import script |
| [include/FreeRTOSConfig.h](include/FreeRTOSConfig.h) | BSD-3-Clause | Derived from Raspberry Pi pico-examples |

## Font data

| File | Provenance |
|------|------------|
| [src/font_8x16.c](src/font_8x16.c) | Derived from the public-domain IBM VGA 8×8 font |
