cmake_minimum_required(VERSION 3.15)

if (NOT PLATFORM MATCHES "^(siemens|apoxi)$")
	message(FATAL_ERROR "Set PLATFORM to siemens or apoxi, or run build.sh")
endif()
set(BOARD "${PLATFORM}-pmb8876")
if (NOT DEFINED LINK)
	set(LINK usart)
endif()
if (NOT LINK MATCHES "^(usart|usb)$")
	message(FATAL_ERROR "LINK must be usart or usb")
endif()

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)
set(BOOT extram)
set(ANY_CPU ON)

project(flasher89 LANGUAGES C ASM)
add_subdirectory(${PMB887X_LIB_PATH} libpmb887x)

add_executable(flasher89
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
	src/links/${LINK}.c
	src/lz4-compress.c
	src/lz4-decompress.c
	src/main.c
	src/md5.c
	src/platforms/${PLATFORM}.c
	src/protocol.c
	src/watchdog.c
)
target_compile_options(flasher89 PUBLIC -Os -Wall -Wextra -Werror)
target_link_libraries(flasher89 PUBLIC pmb887x)
target_output_bin(flasher89)
