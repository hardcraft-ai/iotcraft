# SPDX-License-Identifier: Apache-2.0
# Room multitool, Pico W on jumper wires. Build:
#   cmake -S . -B build -G Ninja -DPICO_SDK_PATH=/path/to/pico-sdk [-DCRAFTCORE_PATH=/path/to/craftcore]
#   ninja -C build
cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico_w CACHE STRING "Board type")
if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
endif()
if(NOT PICO_SDK_PATH)
    message(FATAL_ERROR "Set PICO_SDK_PATH to a Pico SDK checkout")
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(room_multitool_pico_w C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(ROOM_VERSION "0.2.0" CACHE STRING "Firmware version")

# craftcore: the line protocol on USB, TCP and Bluetooth, identity, Wi-Fi settings and firmware update.
# Fetched at a pinned commit; -DCRAFTCORE_PATH=/path/to/craftcore uses a local checkout.
set(CRAFTCORE_COMMIT "a319656ee6bac4505a238e9ed0e3e4b7d81f92e3" CACHE STRING "craftcore commit to build against")
if(NOT CRAFTCORE_PATH)
    include(FetchContent)
    FetchContent_Declare(craftcore GIT_REPOSITORY https://github.com/hardcraft-ai/craftcore.git GIT_TAG ${CRAFTCORE_COMMIT})
    FetchContent_MakeAvailable(craftcore)
    set(CRAFTCORE_PATH ${craftcore_SOURCE_DIR})
endif()
include(${CRAFTCORE_PATH}/fw-pico/craftcore.cmake)

set(REPO ${CMAKE_CURRENT_LIST_DIR}/../../../../..)     # the IoTCraft repository
set(LIB ${REPO}/lib)
set(CORE ${REPO}/devices/room-multitool/core)

add_executable(room-multitool
    main.c
    ${CORE}/room.c
    ${LIB}/sensors.c ${LIB}/ld2410.c
    ${LIB}/pico/softi2c.c ${LIB}/pico/pio_uart.c ${LIB}/pico/ir.c)
pico_generate_pio_header(room-multitool ${LIB}/pico/pio_uart.pio)
target_include_directories(room-multitool PRIVATE . ${CORE} ${LIB} ${LIB}/pico)
target_compile_definitions(room-multitool PRIVATE
    USBD_MANUFACTURER="Hardcraft"
    USBD_PRODUCT="IoTCraft room multitool"
    CYW43_HOST_NAME="iotcraft"
)
target_compile_options(room-multitool PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(room-multitool hardware_pio hardware_pwm hardware_adc hardware_clocks)
craft_firmware(room-multitool VERSION ${ROOM_VERSION})
