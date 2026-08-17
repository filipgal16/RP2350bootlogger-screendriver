# RP2350 Boot Logger & Screen Driver

Firmware for the Raspberry Pi **RP2350** co-processor on Flipper One. Before the Rockchip RK3576 Linux CPU takes over the panel via the SPI framebuffer interconnect, this firmware:

1. Receives ASCII boot logs from the RK3576 over UART (115200 8N1).
2. Renders them in real time as a scrolling monospaced terminal on an ST7789 TFT.

Stack: **Pico SDK 2.x** (C11) + **FreeRTOS SMP** (static allocation, dual Cortex-M33).

## Architecture

```
RK3576 UART TX  -->  UART RX IRQ (notify)
                         |
                    UART_Rx_Task  (core 0, high priority)
                         |  drain HW FIFO
                    32 KiB ring buffer
                         |
                    Display_Task  (core 1, 30 FPS)
                         |  wrap / scroll
                    ST7789 over SPI
```

No `malloc`/`free` is used for the log ring, character grid, line buffer, or task stacks.

## Repository layout

| Path | Role |
|---|---|
| `include/board_config.h` | Clocks, UART/SPI pins, panel geometry, colours |
| `include/hw_init.h`, `src/hw_init.c` | Clock, UART, SPI, LCD GPIOs |
| `include/log_buffer.h`, `src/log_buffer.c` | Thread-safe UART ring buffer |
| `include/display.h`, `src/display.c` | ST7789 driver + terminal (wrap/scroll) |
| `include/font.h`, `src/font_8x16.c` | 8x16 monospaced glyphs |
| `include/FreeRTOSConfig.h` | SMP, static allocation, 1 kHz tick |
| `src/main.c` | `UART_Rx_Task` and `Display_Task` |
| `CMakeLists.txt` | Pico SDK + FreeRTOS-Kernel link |

## Default pin map (Pico 2)

These are documented defaults. Change them in `include/board_config.h` to match the Flipper One pinmux.

| Signal | GPIO | Notes |
|---|---|---|
| UART1 TX | GP4 | Parked; logger is RX-only |
| UART1 RX | GP5 | RK3576 boot console TX, 115200 8N1 |
| SPI0 SCK | GP18 | ST7789 SCK |
| SPI0 MOSI | GP19 | ST7789 SDA |
| LCD CS | GP17 | Active low |
| LCD DC | GP20 | 0 = command, 1 = data |
| LCD RESET | GP21 | Active low pulse at init |
| LCD backlight | GP22 | Active high |

Panel: 240x320 RGB565, 8x16 font (30 columns x 20 rows), green-on-black.

## Build

Requires:

- [Pico SDK](https://github.com/raspberrypi/pico-sdk) 2.x with submodules
- [FreeRTOS-Kernel](https://github.com/raspberrypi/FreeRTOS-Kernel) with the RP2350 GCC port (`portable/ThirdParty/GCC/RP2350_ARM_NTZ`)
- `arm-none-eabi-gcc`, CMake >= 3.13

```bash
git clone https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk && git submodule update --init && cd ..

git clone https://github.com/raspberrypi/FreeRTOS-Kernel.git

export PICO_SDK_PATH=$PWD/pico-sdk
export FREERTOS_KERNEL_PATH=$PWD/FreeRTOS-Kernel

cmake -S . -B build -DPICO_BOARD=pico2
cmake --build build
```

Flash `build/boot_logger.uf2` onto the RP2350 (BOOTSEL mass-storage, or `picotool load`).

If CMake cannot find the kernel, pass it explicitly:

```bash
cmake -S . -B build -DPICO_BOARD=pico2 -DFREERTOS_KERNEL_PATH=/path/to/FreeRTOS-Kernel
```

The import script also accepts the community-supported port layout under `portable/ThirdParty/Community-Supported-Ports/GCC/RP2350_ARM_NTZ`.

## Runtime behaviour

- **UART RX IRQ** only notifies. It does not copy bytes (avoids doing work in IRQ) and masks further RX IRQs until the task has drained the 32-byte hardware FIFO. The FIFO trigger is set to 1/8 full, and the Pico SDK also enables the receive-timeout IRQ so single characters still wake the task.
- **UART_Rx_Task** pushes every received byte into the ring. If the ring is full the oldest byte is overwritten and an overflow counter increases; the producer never blocks.
- **Display_Task** runs at 30 FPS, feeds the terminal emulator, and SPI-bursts only dirty 16-pixel-tall glyph rows.

A splash line (`RP2350 boot logger`) is drawn at boot so a silent UART still proves the panel path works.

## Out of scope

- Handover of the SPI bus to the Linux framebuffer
- ILI9341 init (ST7789 only; MADCTL/init is isolated in `display.c`)
- USB stdio as a log source
