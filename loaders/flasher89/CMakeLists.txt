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
	src/commands/search.c
	src/commands/set-speed.c
	src/commands/write.c
	src/cache.c
	src/clocks.c
	src/dma-tx.c
	src/flash.c
	src/frame.c
	src/link-usart.c
	src/link-usb.c
	src/link.c
	src/main.c
	src/platform.c
	src/protocol.c
	src/tx-queue.c
	src/watchdog.c
)
set(COMMON_SOURCES
	${PMB887X_LIB_PATH}/common/lz4/lz4-compress.c
	${PMB887X_LIB_PATH}/common/lz4/lz4-decompress.c
	${PMB887X_LIB_PATH}/common/md5/md5.c
	${PMB887X_LIB_PATH}/common/xxh32/xxh32.c
)

add_subdirectory(../../third_party/libnor third_party/libnor)
target_compile_options(nor PRIVATE -Os -Wall -Wextra -Werror)

function(add_flasher platform)
	set(target flasher89-${platform})
	add_executable(${target} ${FLASHER_SOURCES} ${COMMON_SOURCES})
	target_compile_options(${target} PRIVATE -Os -Wall -Wextra -Werror)
	target_compile_definitions(${target} PUBLIC BOOT_HEADER_ANY_CPU)
	target_bsp_setup(${target} BOARD ${platform}-pmb8876 BOOT extram)
	target_link_libraries(${target} PRIVATE pmb887x libnor::nor)
endfunction()

foreach(platform siemens apoxi)
	add_flasher(${platform})
endforeach()
