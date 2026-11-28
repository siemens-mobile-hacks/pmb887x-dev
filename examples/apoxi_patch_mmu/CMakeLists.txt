cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(app LANGUAGES C ASM)

add_executable(app main.c init.S)
target_compile_options(app PUBLIC -Os -Werror -Wall -Wno-unused-variable -Wno-unused-function)
target_bsp_setup(app BOARD "${BOARD}" BOOT none)
target_link_options(app PUBLIC -pie -fPIE)
