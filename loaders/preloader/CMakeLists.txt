cmake_minimum_required(VERSION 3.15)

if (NOT BOARD)
	message(FATAL_ERROR "Set BOARD or run build.sh")
endif()

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(preloader LANGUAGES C ASM)

add_executable(preloader src/crc.c src/main.c src/sdram.c ${PMB887X_LIB_PATH}/common/lz4/lz4-decompress.c)
target_compile_options(preloader PUBLIC -Os)
target_bsp_setup(preloader BOARD ${BOARD} BOOT tcm SIGNED)
target_link_libraries(preloader PRIVATE pmb887x)
