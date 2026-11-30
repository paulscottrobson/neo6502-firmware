cmake_minimum_required(VERSION 3.14)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 23)


if(NOT DEFINED ENV{PICO_SDK_FETCH_FROM_GIT})
    set(PICO_SDK_FETCH_FROM_GIT on)
    message("Defaulting PICO_SDK_FETCH_FROM_GIT")
endif()
#
#   Third-party sources (Pico SDK, TinyUSB, PicoDVI, FatFS) are fetched at pinned commits
#   into one directory shared by the SD card and USB builds, so each is downloaded once.
#   Set NEO_DEPS_DIR in the environment to keep them somewhere else (CI caches it).
#   (A cache entry, not a plain variable : including FetchContent would replace that.)
#
if(DEFINED ENV{NEO_DEPS_DIR})
    set(FETCHCONTENT_BASE_DIR "$ENV{NEO_DEPS_DIR}" CACHE PATH "Third-party sources" FORCE)
else()
    set(FETCHCONTENT_BASE_DIR "${CMAKE_CURRENT_LIST_DIR}/build/_deps" CACHE PATH "Third-party sources" FORCE)
endif()
include(pico_sdk_import.cmake)

project(firmware C CXX ASM)

include(FetchContent)

# if((NOT DEFINED ENV{PICO_TINYUSB_FETCH_FROM_GIT}) OR ENV{PICO_TINYUSB_FETCH_FROM_GIT})
if(DEFINED ENV{PICO_TINYUSB_PATH})
    set(tinyusb_SOURCE_DIR $ENV{PICO_TINYUSB_PATH})
else()
    FetchContent_Declare(
        tinyusb
        GIT_REPOSITORY https://github.com/hathach/tinyusb.git
        GIT_TAG        dae3f9a366bfcddbf9dcf1b48d7500286a849539 # 0.21.0
    )
    FetchContent_MakeAvailable(tinyusb)
endif()
set(PICO_TINYUSB_PATH ${tinyusb_SOURCE_DIR})

pico_sdk_init()

add_compile_options(-Wall -Werror -O2)

# To change the default serial config for all apps, pass e.g.
#   cmake -DDVI_DEFAULT_SERIAL_CONFIG=pimoroni_demo_hdmi_cfg ..
# then rebuild. This is applied via target_compile_definitions on each app
# individually.
set(DVI_DEFAULT_SERIAL_CONFIG "pico_sock_cfg" CACHE STRING
    "Select a default pin configuration from common_dvi_pin_configs.h")

include_directories(
    include
    common/include
)

if(DEFINED ENV{PICO_DVI_PATH})
    set(picodvi_SOURCE_DIR $ENV{PICO_DVI_PATH})
else()
    FetchContent_Declare(
        PicoDVI
        GIT_REPOSITORY https://github.com/Wren6991/PicoDVI
        GIT_TAG        dccd738bfa9af75badcb32acde3e41bd6a3fa30a # master on 01/08/2026, the version builds were using
    )
    FetchContent_MakeAvailable(PicoDVI)
endif()
# Built in this build's own directory : only the sources are shared by the SD card and USB builds.
add_subdirectory(${picodvi_SOURCE_DIR}/software/libdvi ${CMAKE_BINARY_DIR}/_deps/picodvi-build)

add_library(fatfs INTERFACE)
# Keep the existing FatFs R0.15 sources/configuration: TinyUSB 0.21 no longer
# bundles FatFs. This isolates the USB host upgrade from filesystem changes.
target_sources(fatfs INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/lib/fatfs/source/ff.c
    ${CMAKE_CURRENT_LIST_DIR}/lib/fatfs/source/ffsystem.c
    ${CMAKE_CURRENT_LIST_DIR}/lib/fatfs/source/ffunicode.c
)
target_include_directories(fatfs INTERFACE ${CMAKE_CURRENT_LIST_DIR}/lib/fatfs/source/)

add_subdirectory(sources)

pico_enable_stdio_usb(firmware 0)
pico_enable_stdio_uart(firmware 0)
