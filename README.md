# RP2350 Boot Logger & Screen Driver

Firmware for the Raspberry Pi **RP2350** co-processor on Flipper One. Before the Rockchip RK3576 Linux CPU takes over the panel via the SPI framebuffer interconnect, this firmware:

1. Sequences RK3576 power and boot over GPIO.
2. Receives ASCII boot logs from the RK3576 over UART (115200 8N1).
3. Renders them as a scrolling monospaced terminal on the **256×144** built-in LCD.
4. Hands the SPI bus to the RK3576 when Linux asserts **FB_READY**, then blits incoming RGB565 frames.

Stack: **Pico SDK 2.x** (C11) + **FreeRTOS SMP** (static allocation, dual Cortex-M33).

## Architecture

```
RK3576 UART TX  -->  UART RX IRQ (notify)
                         |
                    UART_Rx_Task  (core 0)
                         |
                    32 KiB ring buffer
                         |
                    Display_Task  (core 1, 30 FPS)
                         |  boot: terminal over SPI
                         |  runtime: RGB565 framebuffer blit
                    256x144 LCD

BootPoll_Task  -->  boot_control_poll() + spi_handover_poll()
                         |
                    FB_READY GPIO --> SPI slave (framebuffer in)
```

No `malloc`/`free` is used for the log ring, character grid, framebuffer staging, or task stacks.

## Repository layout

| Path | Role |
|---|---|
| `boards/flipper_one.h` | Flipper One pinmux, 256×144 geometry (default) |
| `boards/pico2_dev.h` | Pico 2 + ST7789 breadboard defaults |
| `include/board_config.h` | Clocks, terminal geometry, board selection |
| `include/boot_control.h`, `src/boot_control.c` | RK3576 power/boot GPIO FSM |
| `include/spi_handover.h`, `src/spi_handover.c` | SPI master → slave handover |
| `include/hw_init.h`, `src/hw_init.c` | Clock, UART, SPI, LCD GPIOs |
| `include/log_buffer.h`, `src/log_buffer.c` | Thread-safe UART ring buffer |
| `include/display.h`, `src/display.c` | Panel driver + terminal + framebuffer blit |
| `include/font.h`, `src/font_8x16.c` | 8×16 monospaced glyphs |
| `include/FreeRTOSConfig.h` | SMP, static allocation, 1 kHz tick |
| `src/main.c` | UART, Display, and BootPoll tasks |
| `CMakeLists.txt` | Pico SDK + FreeRTOS-Kernel link |

## Pin map (Flipper One — validate against hardware docs)

| Signal | GPIO | Notes |
|---|---|---|
| UART1 RX | GP12 | RK3576 boot console TX, 115200 8N1 |
| UART1 TX | GP13 | Parked; logger is RX-only |
| SPI0 SCK | GP14 | CPU↔MCU interconnect / panel |
| SPI0 MOSI | GP15 | Panel data during boot |
| SPI0 MISO | GP16 | Framebuffer ingress from RK3576 |
| LCD CS | GP17 | Active low; tri-stated at handover |
| LCD DC | GP18 | 0 = command, 1 = data |
| LCD RESET | GP19 | Active low pulse at init |
| LCD backlight | GP20 | Active high |
| CPU_PWR_EN | GP21 | Hold RK3576 power rails |
| CPU_BOOT | GP22 | Boot mode strap |
| FB_READY | GP23 | Input: Linux framebuffer ready |
| CPU_PG | GP24 | Input: RK3576 power-good |

Panel: **256×144** RGB565, 8×16 font (32 columns × 9 rows), green-on-black.

## Build

Requires:

- [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.x with submodules
- [FreeRTOS-Kernel](https://github.com/raspberrypi/FreeRTOS-Kernel) with the RP2350 GCC port
- `arm-none-eabi-gcc`, CMake ≥ 3.13

**Flipper One (default):**

```bash
export PICO_SDK_PATH=/path/to/pico-sdk
export FREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel

cmake -S . -B build -DBOARD_TARGET=flipper_one
cmake --build build
```

**Pico 2 dev kit (240×320 ST7789 breadboard):**

```bash
cmake -S . -B build -DBOARD_TARGET=pico2_dev
cmake --build build
```

Flash `build/boot_logger.uf2` onto the RP2350 (BOOTSEL mass-storage, or `picotool load`).

## Runtime behaviour

- **boot_control** asserts CPU power, releases boot strap, waits for power-good (or times out on dev kit), then watches **FB_READY**.
- **UART RX IRQ** only notifies; the receive task drains the hardware FIFO.
- **Display_Task** renders boot logs until handover, then blits full RGB565 frames from the RK3576.
- **spi_handover** tri-states panel CS, reconfigures SPI as slave, and receives `256×144×2` byte frames.

A splash line (`RP2350 boot logger`) is drawn at boot so a silent UART still proves the panel path works.

## Linux-side contract (RK3576)

1. Stream boot console on the shared UART until userspace is up.
2. When the framebuffer driver is ready, assert **FB_READY** (GP23).
3. Clock RGB565 frames (73728 bytes, 256×144) over SPI with the RP2350 configured as slave.

## Out of scope

- I²C command/event bus (buttons, touch, haptics, LEDs)
- FlipCTL menu applications (pre-Linux firmware only)
- USB stdio as a log source

## License

Project source is licensed under the **0BSD** license — the most permissive
[OSI-approved](https://opensource.org/licenses) license (no attribution
required for this project's original code). See [LICENSE](LICENSE).

Third-party components (Pico SDK, FreeRTOS, import scripts) remain under their
own licenses. See [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
