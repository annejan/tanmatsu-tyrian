# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# What is built of the unchanged OpenTyrian2000 (opentyrian2000/, a
# submodule), for the badge (CMakeLists.txt) and for a PC
# (host/CMakeLists.txt). Three files are copied into the build folder with a
# change; the submodule stays as it is.

set(TY_BASE ${CMAKE_CURRENT_LIST_DIR})
if(NOT DEFINED TY_ENGINE)  # another checkout, for a test on a PC
    set(TY_ENGINE ${TY_BASE}/opentyrian2000)
endif()
set(TY_SRC ${TY_ENGINE}/src)

file(GLOB TY_SRCS ${TY_SRC}/*.c)
# video*.c: port/ty_video.c. opentyr.c, opl.c, tyrian2.c: the changed copies.
list(FILTER TY_SRCS EXCLUDE REGEX "/(video|video_scale|video_scale_hqNx|opentyr|opl|tyrian2)\\.c$")

# Replaces text in a copy of an engine file, and stops when the text is not
# there: an update of the engine must not lose a change without a word.
function(ty_change file old new)
    file(READ ${file} text)
    string(FIND "${text}" "${old}" at)
    if(at EQUAL -1)
        message(FATAL_ERROR "Not found in ${file}: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" text "${text}")
    file(WRITE ${file} "${text}")
endfunction()

# ty_make_changed_sources(<folder>): sets TY_CHANGED_SRCS.
function(ty_make_changed_sources folder)
    file(MAKE_DIRECTORY ${folder}/new)
    set(names opentyr.c opl.c tyrian2.c)
    foreach(name ${names})
        configure_file(${TY_SRC}/${name} ${folder}/new/${name} COPYONLY)
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy ${TY_SRC}/${name} ${folder}/new/${name})
    endforeach()

    # The badge has one display and one scaler: no menu items for them.
    set(line "{ MENU_ITEM_DISPLAY, \"Display:\", \"Change the display mode.\", getDisplayPickerItemsCount, getDisplayPickerItem },")
    ty_change(${folder}/new/opentyr.c "${line}" "")
    set(line "{ MENU_ITEM_SCALER, \"Scaler:\", \"Change the pixel art scaling algorithm.\", getScalerPickerItemsCount, getScalerPickerItem },")
    ty_change(${folder}/new/opentyr.c "${line}" "")

    # The P4 has no double precision unit: the OPL emulator in single
    # precision (host/opl_compare.c measures the difference).
    ty_change(${folder}/new/opl.c "#define fltype double" "#define fltype float")

    # OpenTyrian 2203768: the script of episode 3 names 5 data cubes before
    # Savara Y, and the game has room for 4.
    ty_change(${folder}/new/tyrian2.c "for (i = 0; i < temp; i++)
						{
							cubeList[i]" "temp = MIN(temp, COUNTOF(cubeList));
						for (i = 0; i < temp; i++)
						{
							cubeList[i]")
    ty_change(${folder}/new/tyrian2.c "cubeMax = atoi(s + 4);" "cubeMax = MIN(atoi(s + 4), COUNTOF(cubeList));")

    # Only a real change touches the file that the compiler reads.
    foreach(name ${names})
        execute_process(COMMAND ${CMAKE_COMMAND} -E copy_if_different ${folder}/new/${name} ${folder}/${name})
    endforeach()
    set(TY_CHANGED_SRCS ${folder}/opentyr.c ${folder}/opl.c ${folder}/tyrian2.c PARENT_SCOPE)
endfunction()

set(TY_PORT_SRCS
    ${TY_BASE}/port/ty_sdl.c
    ${TY_BASE}/port/ty_files.c
    ${TY_BASE}/port/ty_script.c
)
# This one sees the engine's headers and is built as an engine file.
set(TY_ENGINE_PORT_SRCS ${TY_BASE}/port/ty_video.c)

set(TY_INCS ${TY_BASE}/shim ${TY_BASE}/port ${TY_SRC})

# TARGET_UNIX and NDEBUG are upstream's own (its Makefile): with NDEBUG the
# logos are shown, and the asserts are off.
set(TY_ENGINE_OPTIONS
    -w -std=gnu17 -DTARGET_UNIX -DNDEBUG
    -DTYRIAN_DIR="." -DOPENTYRIAN_VERSION="aad5aca"
    -include ${TY_BASE}/port/ty_prefix.h
)
