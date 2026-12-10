# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico_w CACHE STRING "Board type")
if(NOT PICO_SDK_PATH)
    set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
endif()
if(NOT PICO_SDK_PATH)
    message(FATAL_ERROR "Set PICO_SDK_PATH to a Pico SDK checkout")
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(iotcraft_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(IOTCRAFT_VERSION "0.1.0" CACHE STRING "Firmware version")

# craftcore: the line protocol on USB, TCP and Bluetooth, identity, Wi-Fi settings and firmware update, shared by
# every Hardcraft device. Fetched at a pinned commit; -DCRAFTCORE_PATH=/path/to/craftcore uses a local checkout.
set(CRAFTCORE_COMMIT "a319656ee6bac4505a238e9ed0e3e4b7d81f92e3" CACHE STRING "craftcore commit to build against")
if(NOT CRAFTCORE_PATH)
    include(FetchContent)
    FetchContent_Declare(craftcore GIT_REPOSITORY https://github.com/hardcraft-ai/craftcore.git GIT_TAG ${CRAFTCORE_COMMIT})
    FetchContent_MakeAvailable(craftcore)
    set(CRAFTCORE_PATH ${craftcore_SOURCE_DIR})
endif()
include(${CRAFTCORE_PATH}/fw-pico/craftcore.cmake)

add_executable(iotcraft-room src/main.c src/sensors.c src/radar.c src/ir.c)
target_include_directories(iotcraft-room PRIVATE src)
target_compile_definitions(iotcraft-room PRIVATE
    USBD_MANUFACTURER="Hardcraft"
    USBD_PRODUCT="IoTCraft room sensor"
    CYW43_HOST_NAME="iotcraft"
)
target_compile_options(iotcraft-room PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(iotcraft-room hardware_i2c hardware_uart hardware_pwm hardware_adc)
craft_firmware(iotcraft-room VERSION ${IOTCRAFT_VERSION})
