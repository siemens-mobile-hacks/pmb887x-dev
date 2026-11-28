cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(flasher89 LANGUAGES C ASM)

set(FLASHER_SOURCES
	src/commands/blank-check.c
	src/commands/dump-cfi.c
	src/commands/exit.c
	src/commands/flash-info.c
	src/commands/hash.c
	src/commands/hello.c
	src/commands/ping.c
	src/commands/read.c
	src/commands/set-speed.c
	src/commands/write.c
	src/clocks.c
	src/crc.c
	src/flash-amd.c
	src/flash-intel.c
	src/flash.c
	src/frame.c
	src/lz4-compress.c
	src/lz4-decompress.c
	src/main.c
	src/md5.c
	src/protocol.c
	src/watchdog.c
)
set(PRE_SOURCES src/pre/crc.c src/pre/main.c)
set_source_files_properties(
	${PRE_SOURCES} src/pre/watchdog-siemens.c src/pre/watchdog-apoxi.c
	PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Werror"
)

function(add_flasher platform link)
	set(target flasher89-${platform}-${link})
	add_executable(${target} ${FLASHER_SOURCES} src/links/${link}.c src/platforms/${platform}.c)
	target_compile_options(${target} PRIVATE -Os -Wall -Wextra -Werror)
	target_bsp_setup(${target} BOARD ${platform}-pmb8876 BOOT extram ANY_CPU)
	target_link_libraries(${target} PRIVATE pmb887x)
endfunction()

function(add_flasher_pre name platform board)
	set(target flasher89-pre-${name})
	add_executable(${target} ${PRE_SOURCES} src/pre/sdram.c src/pre/watchdog-${platform}.c)
	target_compile_options(${target} PRIVATE -Os)
	target_bsp_setup(${target} BOARD ${board} BOOT tcm SIGNED ${ARGN})
	target_link_libraries(${target} PRIVATE pmb887x)
endfunction()

add_flasher(siemens usart)
add_flasher(apoxi usart)
add_flasher(apoxi usb)

add_flasher_pre(siemens siemens siemens-pmb8876 ANY_CPU)
add_flasher_pre(apoxi-pmb8875 apoxi apoxi-pmb8875)
add_flasher_pre(apoxi-pmb8876 apoxi apoxi-pmb8876)
