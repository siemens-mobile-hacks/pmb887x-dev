cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../../lib/toolchain.cmake)

project(app LANGUAGES C ASM)

add_compile_options(-Os -marm -fpie)

add_executable(app
	../common/entry.S
	../common/app.c
	../common/mmu.c
	${PMB887X_LIB_PATH}/common/flash/flash-amd.c
	${PMB887X_LIB_PATH}/common/flash/flash-intel.c
	${PMB887X_LIB_PATH}/common/flash/flash.c
	${PMB887X_LIB_PATH}/common/md5/md5.c
	${PMB887X_LIB_PATH}/cpu.c
	main.c
)
target_include_directories(app PRIVATE ../common)
target_compile_options(app PRIVATE -Wall -Wextra -Werror)
target_bsp_setup(app BOARD "${BOARD}" LDSCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/../common/app.ld)
target_link_options(app PRIVATE -pie LINKER:--no-dynamic-linker,-z,noexecstack)
target_link_libraries(app PRIVATE printf::printf)
