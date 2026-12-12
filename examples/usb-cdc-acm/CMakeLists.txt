cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(app LANGUAGES C ASM)

add_executable(app main.c ../../lib/usb-cdc-acm.c ../../unit/cgu/clock.c)
target_include_directories(app PRIVATE ../../unit)
target_compile_options(app PUBLIC -Os)
target_bsp_setup(app BOARD "${BOARD}" BOOT "${BOOT}")
target_link_libraries(app PRIVATE pmb887x)
