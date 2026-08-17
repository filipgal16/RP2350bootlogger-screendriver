cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico2 CACHE STRING "RP2350 board (Pico 2)")

include(${CMAKE_CURRENT_LIST_DIR}/pico_sdk_import.cmake)

project(rp2350_boot_logger C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

# Consumed by the RP2350 FreeRTOS port (library.cmake) so kernel sources
# can #include "FreeRTOSConfig.h".
set(FREERTOS_CONFIG_FILE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/include CACHE PATH
    "Directory containing FreeRTOSConfig.h")

include(${CMAKE_CURRENT_LIST_DIR}/FreeRTOS_Kernel_import.cmake)

add_executable(boot_logger
    src/main.c
    src/hw_init.c
    src/display.c
    src/log_buffer.c
    src/font_8x16.c
)

target_include_directories(boot_logger PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/include
)

target_link_libraries(boot_logger PRIVATE
    pico_stdlib
    hardware_uart
    hardware_spi
    hardware_gpio
    hardware_clocks
    hardware_irq
    pico_sync
    FreeRTOS-Kernel
)

pico_enable_stdio_usb(boot_logger 0)
pico_enable_stdio_uart(boot_logger 0)

pico_add_extra_outputs(boot_logger)

pico_set_program_name(boot_logger "rp2350_boot_logger")
pico_set_program_description(boot_logger "RK3576 UART boot log terminal on ST7789")
