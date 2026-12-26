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
