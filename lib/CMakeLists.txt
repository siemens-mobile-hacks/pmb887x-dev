cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE toolchain.cmake)

project(pmb887x LANGUAGES C ASM)

set(options BOARD "${BOARD}" BOOT "${BOOT}")
if (BOOT STREQUAL "custom")
	set(options BOARD "${BOARD}" LDSCRIPT "${LDSCRIPT}")
endif()
if (SECURE_BOOT)
	list(APPEND options SIGNED)
endif()

_bsp_add_printf()
add_library(pmb887x OBJECT ${PMB887X_LIB_SOURCES})
target_compile_options(pmb887x PRIVATE -Os)
target_link_libraries(pmb887x PUBLIC printf::printf)
target_link_options(pmb887x PUBLIC
	"LINKER:--defsym=sprintf=sprintf_"
	"LINKER:--defsym=snprintf=snprintf_"
	"LINKER:--defsym=vsprintf=vsprintf_"
	"LINKER:--defsym=vsnprintf=vsnprintf_"
)
target_bsp_setup(pmb887x ${options})
