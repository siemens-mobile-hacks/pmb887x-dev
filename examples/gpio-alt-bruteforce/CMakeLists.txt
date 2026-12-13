cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(app LANGUAGES C ASM)
set(CMAKE_C_STANDARD 11)

if(NOT BOARD)
    set(BOARD siemens-e71)
endif()
if(NOT BOARD STREQUAL "siemens-e71")
    message(FATAL_ERROR "The GPIO scan is wired for siemens-e71 only")
endif()

add_executable(app main.c)
target_compile_options(app PRIVATE -Os -Wall -Wextra -Werror)
target_bsp_setup(app BOARD "${BOARD}" BOOT extram)
target_link_libraries(app PRIVATE pmb887x)

if(NOT MONITOR_ONLY)
    target_compile_definitions(app PRIVATE MMCI_GPIO_SCAN=1)
    if(SCAN_CABLE)
        target_compile_definitions(app PRIVATE MMCI_GPIO_CABLE=1)
    endif()
endif()
