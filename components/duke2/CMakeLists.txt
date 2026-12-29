# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Duke Nukem II as an ESP-IDF component. sources.cmake lists what is built of
# the two unchanged upstreams (rigel/ and d2r/, submodules).

include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
set(changed ${CMAKE_CURRENT_BINARY_DIR}/changed)
if(CMAKE_BUILD_EARLY_EXPANSION)
    # ESP-IDF reads this file twice; the first pass must make nothing.
    set(DK_SHELL_SRCS)
else()
    dk_make_sources(${changed})
endif()

idf_component_register(
    SRCS ${DK_RIGEL_SRCS} ${DK_SHELL_SRCS} ${DK_BRIDGE_SRCS} ${DK_PORT_SRCS} ${DK_OPL_SRCS}
         port/dk_input.c port/dk_tanmatsu.c
    INCLUDE_DIRS port
    PRIV_INCLUDE_DIRS opl2
    PRIV_REQUIRES esp_timer esp_pm badge-bsp
                  tpk_display tpk_audio tpk_sdlog tpk_crashlog tpk_badge_hid tpk_profiler tpk_heartbeat
    LDFRAGMENTS linker.lf
)
if(CMAKE_BUILD_EARLY_EXPANSION)
    return()
endif()

# Upstream's code is not ours to fix: no warnings for it.
set_property(SOURCE ${DK_RIGEL_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${DK_RIGEL_OPTIONS} -I${DK_RIGEL_INCS})
set_property(SOURCE ${DK_SHELL_SRCS} ${DK_BRIDGE_SRCS} APPEND PROPERTY COMPILE_OPTIONS ${DK_SHELL_OPTIONS} -I${DK_SHELL_DIR})

if(DK_RELEASE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE DK_RELEASE=1)
endif()
