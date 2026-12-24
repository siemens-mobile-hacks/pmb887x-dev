cmake_minimum_required(VERSION 3.15)
set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)
project(sdram_bench LANGUAGES C ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
set(BOOT intram)
set(SOAK_SECONDS 60 CACHE STRING "Duration of the stability run of sdram_tune")
include(../../unit/test.cmake)

set(COMMON_SOURCES
	../bench_common/ebu-clock.c
	../bench_common/mmu.c
	../../unit/cgu/clock.c
	../../loaders/preloader/src/sdram.c
	memory.c
	timings.c
)
add_peripheral_test(sdram_bench main.c ${COMMON_SOURCES})
add_peripheral_test(sdram_tune tune.c ${COMMON_SOURCES} ../bench_common/temperature.c ../../unit/adc/measure.c)
target_compile_definitions(sdram_tune PRIVATE SOAK_SECONDS=${SOAK_SECONDS})
target_link_libraries(sdram_tune PRIVATE m)
foreach(target sdram_bench sdram_tune)
	target_include_directories(${target} PRIVATE ../bench_common ../../loaders/preloader/src)
	target_compile_options(${target} PRIVATE -O2)
endforeach()
set_source_files_properties(../../loaders/preloader/src/sdram.c PROPERTIES COMPILE_OPTIONS -Wno-sign-compare)
