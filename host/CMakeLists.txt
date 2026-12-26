# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The port on a PC, without a window: the same engine and SDL stand-in as on
# the badge, with a script for the input (host_platform.c).
#   cmake -S host -B build-host && make -C build-host
#   build-host/tyhost <data folder> <output folder> <seconds> [script] -- [the engine's options]

cmake_minimum_required(VERSION 3.24)
project(tyhost C)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(SANITIZE "Address and undefined behaviour sanitizers" OFF)

include(${CMAKE_CURRENT_LIST_DIR}/../components/tyrian/sources.cmake)
ty_make_changed_sources(${CMAKE_BINARY_DIR}/changed)

find_package(Threads REQUIRED)
if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined)
    add_link_options(-fsanitize=address,undefined)
endif()
# Some of the engine's globals are in two files.
add_compile_options(-fcommon)

add_executable(tyhost ${TY_SRCS} ${TY_CHANGED_SRCS} ${TY_ENGINE_PORT_SRCS} ${TY_PORT_SRCS} host_platform.c)
target_include_directories(tyhost PRIVATE ${TY_INCS})
set_property(SOURCE ${TY_SRCS} ${TY_CHANGED_SRCS} ${TY_ENGINE_PORT_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${TY_ENGINE_OPTIONS})
set_property(SOURCE ${CMAKE_BINARY_DIR}/changed/opentyr.c APPEND PROPERTY COMPILE_DEFINITIONS main=opentyrian_main)
set_property(SOURCE ${TY_PORT_SRCS} host_platform.c APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
target_link_libraries(tyhost PRIVATE Threads::Threads m)

# The same, with the badge's own USB input code above a USB driver that is not
# real (usb_sim.c). It needs managed_components: build for the badge once.
set(ROOT ${CMAKE_CURRENT_LIST_DIR}/..)
set(HID ${ROOT}/managed_components/badgeteam__hid-host)
set(KIT_HID ${ROOT}/port-kit/components/tpk_badge_hid)
if(EXISTS ${HID}/src/hid_layout.c)
    set(USB_SRCS usb_sim.c ${ROOT}/components/tyrian/port/ty_input.c ${ROOT}/components/tyrian/port/usb_mouse.c
        ${KIT_HID}/src/badge_hid_host.c ${KIT_HID}/src/badge_hid_drivers.c ${HID}/src/hid_layout.c ${HID}/src/hid_gamepad.c)
    add_executable(tyhost_usb ${TY_SRCS} ${TY_CHANGED_SRCS} ${TY_ENGINE_PORT_SRCS} ${TY_PORT_SRCS} host_platform.c ${USB_SRCS})
    target_include_directories(tyhost_usb PRIVATE ${TY_INCS} stubs ${KIT_HID}/include ${HID}/include ${HID}/test_native
        ${ROOT}/managed_components/badgeteam__badge-bsp ${ROOT}/managed_components/espressif__usb_host_hid/include)
    target_compile_definitions(tyhost_usb PRIVATE TYHOST_USB BADGE_HID_NO_NAVIGATION)
    # hid-host's test folder has an esp_log.h too: ours goes first.
    target_link_libraries(tyhost_usb PRIVATE Threads::Threads m)
endif()
