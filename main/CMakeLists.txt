# SPDX-FileCopyrightText: 2026 Anne Jan Brouwer
# SPDX-License-Identifier: MIT
idf_component_register(
	SRCS
		"main.c"
	PRIV_REQUIRES
		esp_app_format
		fatfs
		nvs_flash
		badge-bsp
		pax-gfx
		duke2
		tpk_audio
		tpk_sdlog
		tpk_crashlog
		tpk_heartbeat
	INCLUDE_DIRS
		"."
)
if(DK_RELEASE)
	target_compile_definitions(${COMPONENT_LIB} PRIVATE DK_RELEASE=1)
endif()
