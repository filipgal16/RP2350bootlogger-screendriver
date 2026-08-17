cmake_minimum_required(VERSION 3.13)

set(BOARD_TARGET flipper_one CACHE STRING "Board pin map: flipper_one or pico2_dev")
set_property(CACHE BOARD_TARGET PROPERTY STRINGS flipper_one pico2_dev)

if(BOARD_TARGET STREQUAL "pico2_dev")
    set(PICO_BOARD pico2 CACHE STRING "RP2350 board (Pico 2 dev kit)" FORCE)
else()
    set(PICO_BOARD pico2 CACHE STRING "RP2350 silicon (Flipper One pinmux via boards/)" FORCE)
endif()

include(${CMAKE_CURRENT_LIST_DIR}/pico_sdk_import.cmake)

project(rp2350_boot_logger C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

set(FREERTOS_CONFIG_FILE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/include CACHE PATH
    "Directory containing FreeRTOSConfig.h")

include(${CMAKE_CURRENT_LIST_DIR}/FreeRTOS_Kernel_import.cmake)

add_executable(boot_logger
    src/main.c
    src/hw_init.c
    src/display.c
    src/log_buffer.c
    src/font_8x16.c
    src/boot_control.c
    src/spi_handover.c
)

target_include_directories(boot_logger PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/include
    ${CMAKE_CURRENT_LIST_DIR}/boards
)

if(BOARD_TARGET STREQUAL "pico2_dev")
    target_compile_definitions(boot_logger PRIVATE BOARD_TARGET_PICO2_DEV)
endif()

target_link_libraries(boot_logger PRIVATE
    pico_stdlib
    hardware_uart
    hardware_spi
    hardware_gpio
    hardware_clocks
    hardware_irq
    pico_sync
    pico_time
    FreeRTOS-Kernel
)

pico_enable_stdio_usb(boot_logger 0)
pico_enable_stdio_uart(boot_logger 0)

pico_add_extra_outputs(boot_logger)

pico_set_program_name(boot_logger "rp2350_boot_logger")
pico_set_program_description(boot_logger "Flipper One RP2350 boot log + SPI handover")
