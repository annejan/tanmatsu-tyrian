# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# OpenTyrian2000, the free engine for Tyrian 2000, as an ESP-IDF component.
# sources.cmake lists what is built of the unchanged upstream
# (opentyrian2000/, a submodule).

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
set(changed ${CMAKE_CURRENT_BINARY_DIR}/changed)
if(CMAKE_BUILD_EARLY_EXPANSION)
    # ESP-IDF reads this file twice; the first pass must make nothing.
    set(TY_CHANGED_SRCS)
else()
    ty_make_changed_sources(${changed})
endif()

idf_component_register(
    SRCS ${TY_SRCS} ${TY_CHANGED_SRCS} ${TY_ENGINE_PORT_SRCS} ${TY_PORT_SRCS}
         port/ty_input.c port/ty_tanmatsu.c port/usb_mouse.c
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS ${TY_INCS}
    PRIV_REQUIRES esp_timer esp_pm badge-bsp
                  tpk_display tpk_audio tpk_sdlog tpk_crashlog tpk_badge_hid tpk_profiler tpk_heartbeat
    LDFRAGMENTS linker.lf
)
if(CMAKE_BUILD_EARLY_EXPANSION)
    return()
endif()

# Upstream's code is not ours to fix: no warnings for it. -fcommon: some of
# its globals are in two files.
set_property(SOURCE ${TY_SRCS} ${TY_CHANGED_SRCS} ${TY_ENGINE_PORT_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${TY_ENGINE_OPTIONS})
# Constants as float too: the OPL emulator compares with one for each sample
# of each operator, and the P4 does `double` in software.
set_property(SOURCE ${changed}/opl.c APPEND PROPERTY COMPILE_OPTIONS -fsingle-precision-constant)
set_property(SOURCE ${changed}/opentyr.c APPEND PROPERTY COMPILE_DEFINITIONS main=opentyrian_main)

if(TY_RELEASE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE TY_RELEASE=1)
endif()
if(TY_TEST_ENGINE)
	target_compile_definitions(${COMPONENT_LIB} PRIVATE TY_TEST_ENGINE=1)
endif()
