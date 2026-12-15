include_guard(GLOBAL)

set(PMB887X_LIB_SOURCES
	"${PMB887X_LIB_PATH}/init/header.S"
	"${PMB887X_LIB_PATH}/init/start.S"
	"${PMB887X_LIB_PATH}/init/relocate.S"
	"${PMB887X_LIB_PATH}/init/signature.S"
	"${PMB887X_LIB_PATH}/init/reset_handler.c"
	"${PMB887X_LIB_PATH}/usart.c"
	"${PMB887X_LIB_PATH}/usb.c"
	"${PMB887X_LIB_PATH}/sio.c"
	"${PMB887X_LIB_PATH}/i2c.c"
	"${PMB887X_LIB_PATH}/i2c-v1.c"
	"${PMB887X_LIB_PATH}/i2c-v2.c"
	"${PMB887X_LIB_PATH}/pmb681x.c"
	"${PMB887X_LIB_PATH}/printf.c"
	"${PMB887X_LIB_PATH}/wdt.c"
	"${PMB887X_LIB_PATH}/stopwatch.c"
	"${PMB887X_LIB_PATH}/dmac.c"
	"${PMB887X_LIB_PATH}/irq.c"
	"${PMB887X_LIB_PATH}/cpu.c"
)

set(PMB887X_SIEMENS_SOURCES
	"${PMB887X_LIB_PATH}/siemens/pasic.c"
	"${PMB887X_LIB_PATH}/siemens/audio-script.c"
	"${PMB887X_LIB_PATH}/siemens/audio-route.c"
)

function(_bsp_add_printf)
	if (TARGET printf::printf)
		return()
	endif()

	set(BUILD_SHARED_LIBS OFF)
	set(PRINTF_BUILD_TESTS OFF)
	set(PRINTF_NO_INSTALL ON)
	set(SUPPORT_DECIMAL_SPECIFIERS OFF)
	set(SUPPORT_EXPONENTIAL_SPECIFIERS OFF)
	set(SUPPORT_MSVC_STYLE_INTEGER_SPECIFIERS OFF)
	set(SUPPORT_WRITEBACK_SPECIFIER OFF)
	set(SUPPORT_LONG_LONG OFF)
	set(USE_DOUBLE_INTERNALLY OFF)
	set(CHECK_FOR_NUL_IN_FORMAT_SPECIFIER OFF)
	set(ALIAS_STANDARD_FUNCTION_NAMES NONE CACHE STRING "" FORCE)
	add_subdirectory("${PMB887X_LIB_PATH}/../third_party/printf" "${CMAKE_BINARY_DIR}/third_party/printf" EXCLUDE_FROM_ALL)
	target_compile_options(printf PRIVATE -Os)
endfunction()

function(_bsp_add_library)
	if (TARGET pmb887x)
		return()
	endif()
	if (NOT CMAKE_ASM_COMPILER_LOADED)
		message(FATAL_ERROR "The BSP library needs ASM in the project LANGUAGES")
	endif()

	_bsp_add_printf()
	add_library(pmb887x INTERFACE)
	target_sources(pmb887x INTERFACE ${PMB887X_LIB_SOURCES})
	target_link_libraries(pmb887x INTERFACE printf::printf)
	add_library(pmb887x_siemens INTERFACE)
	target_sources(pmb887x_siemens INTERFACE ${PMB887X_SIEMENS_SOURCES})
	target_link_options(pmb887x INTERFACE
		"LINKER:--defsym=sprintf=sprintf_"
		"LINKER:--defsym=snprintf=snprintf_"
		"LINKER:--defsym=vsprintf=vsprintf_"
		"LINKER:--defsym=vsnprintf=vsnprintf_"
	)
endfunction()

# target_bsp_setup(<target> [BOARD <board>] [BOOT intram|extram|flash|tcm|none] [LDSCRIPT <file>] [SIGNED])
# Gives <target> its board, boot mode and linker script; an executable also gets its .bin image.
# BOOT none links without a linker script, LDSCRIPT replaces the one of the boot mode.
# SIGNED adds the secure boot header and signs APOXI images.
# Link the target with pmb887x to add the BSP library, which is then built for this board and boot mode.
# Add pmb887x_siemens for the drivers of Siemens phones in lib/siemens.
function(target_bsp_setup target)
	cmake_parse_arguments(ARG "SIGNED" "BOARD;BOOT;LDSCRIPT" "" ${ARGN})
	if (NOT ARG_BOARD)
		set(ARG_BOARD siemens-el71)
	endif()
	if (ARG_LDSCRIPT)
		set(ARG_BOOT custom)
	elseif (NOT ARG_BOOT)
		set(ARG_BOOT intram)
	endif()
	if (ARG_BOOT MATCHES "^(intram|extram|flash|tcm)$")
		set(ARG_LDSCRIPT "${PMB887X_LIB_PATH}/ld/${ARG_BOOT}.ld")
	elseif (NOT ARG_BOOT MATCHES "^(custom|none)$")
		message(FATAL_ERROR "Invalid BOOT: ${ARG_BOOT}")
	endif()

	string(TOUPPER "${ARG_BOARD}" board_id)
	string(REPLACE "-" "_" board_id "${board_id}")
	string(TOUPPER "${ARG_BOOT}" boot_id)
	target_compile_definitions(${target} PUBLIC BOARD_${board_id} BOOT_${ARG_BOOT} BOOT_${boot_id})
	if (ARG_SIGNED)
		target_compile_definitions(${target} PUBLIC SECURE_BOOT)
	endif()
	if (ARG_LDSCRIPT)
		target_link_options(${target} PUBLIC "SHELL:-T ${ARG_LDSCRIPT}")
	endif()

	_bsp_add_library()
	set_source_files_properties(${PMB887X_LIB_SOURCES} ${PMB887X_SIEMENS_SOURCES} PROPERTIES
		COMPILE_OPTIONS "-Os;-Wno-error")
	file(GLOB siemens_audio_scripts CONFIGURE_DEPENDS "${PMB887X_LIB_PATH}/siemens/audio-script/*.bin")
	set_source_files_properties("${PMB887X_LIB_PATH}/siemens/audio-route.c" PROPERTIES
		COMPILE_DEFINITIONS "SIEMENS_AUDIO_SCRIPT_DIR=\"${PMB887X_LIB_PATH}/siemens/audio-script\""
		OBJECT_DEPENDS "${siemens_audio_scripts}")
	get_target_property(type ${target} TYPE)
	if (type STREQUAL "EXECUTABLE")
		target_output_bin(${target})
		if (ARG_SIGNED AND ARG_BOARD MATCHES "^apoxi-")
			target_sign_boot(${target})
		endif()
	endif()
endfunction()
