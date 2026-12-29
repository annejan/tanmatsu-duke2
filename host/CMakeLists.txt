# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
#
# The port on a PC, without a window: the same code as on the badge, with a
# script for the input (host_platform.c).
#   cmake -S host -B build-host && make -C build-host
#   build-host/dkhost <data folder> <output folder> <seconds> [script]
# -DSANITIZE=ON: address and undefined behaviour checks. -DM32=ON: 32 bit, as
# the badge.

cmake_minimum_required(VERSION 3.24)
project(dkhost C)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()
option(SANITIZE "Address and undefined behaviour sanitizers" OFF)
option(M32 "A 32 bit program" OFF)

include(${CMAKE_CURRENT_LIST_DIR}/../components/duke2/sources.cmake)
dk_make_sources(${CMAKE_BINARY_DIR}/changed)

find_package(Threads REQUIRED)
if(SANITIZE)
    # Shifts and unaligned words are how the original works.
    add_compile_options(-fsanitize=address,undefined -fno-sanitize=shift -fno-sanitize=alignment -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined -fno-sanitize=shift)
endif()
if(M32)
    add_compile_options(-m32)
    add_link_options(-m32)
endif()

add_executable(dkhost ${DK_RIGEL_SRCS} ${DK_SHELL_SRCS} ${DK_BRIDGE_SRCS} ${DK_PORT_SRCS} ${DK_OPL_SRCS} host_platform.c)
target_include_directories(dkhost PRIVATE ${DK_INCS})
set_property(SOURCE ${DK_RIGEL_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${DK_RIGEL_OPTIONS} -I${DK_RIGEL_INCS})
set_property(SOURCE ${DK_SHELL_SRCS} ${DK_BRIDGE_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${DK_SHELL_OPTIONS} -I${DK_SHELL_DIR})
set_property(SOURCE ${DK_PORT_SRCS} host_platform.c APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra)
target_link_libraries(dkhost PRIVATE Threads::Threads m)
