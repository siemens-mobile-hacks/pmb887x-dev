cmake_minimum_required(VERSION 3.15)
set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)
project(flash_bench LANGUAGES C ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(BOOT intram)
set(SOAK_SECONDS 60 CACHE STRING "Duration of the stability run of flash_tune")
include(../../unit/test.cmake)

set(COMMON_SOURCES
	../bench_common/ebu-clock.c
	../bench_common/mmu.c
	../../unit/cgu/clock.c
	../../unit/cfi/cfi.c
	../../unit/cfi-intel/intel.c
	flash.c
)
add_peripheral_test(flash_bench main.c ${COMMON_SOURCES})
add_peripheral_test(flash_tune tune.c ${COMMON_SOURCES} ../bench_common/temperature.c ../../unit/adc/measure.c)
target_compile_definitions(flash_tune PRIVATE SOAK_SECONDS=${SOAK_SECONDS})
target_link_libraries(flash_tune PRIVATE m)
foreach(target flash_bench flash_tune)
	target_include_directories(${target} PRIVATE ../bench_common)
	target_compile_options(${target} PRIVATE -O2)
endforeach()
