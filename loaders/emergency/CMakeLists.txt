cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../../lib/toolchain.cmake)

project(emergency LANGUAGES C ASM)

set(EMERGENCY_BOARD siemens-el71)
set(SHARED_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")

set(SIEFFS "${PMB887X_LIB_PATH}/../third_party/sieffs")
add_executable(recovery
	recovery/chaos.c
	recovery/usb-link.c
	recovery/msc.c
	recovery/flash-disk.c
	${PMB887X_LIB_PATH}/usb-cdc-acm.c
	recovery/ffs-disk.c
	${SIEFFS}/src/name_tables.c
	${SIEFFS}/src/sieffs_api.c
	${SIEFFS}/src/sieffs_name.c
	${SIEFFS}/src/sieffs_object.c
	${SIEFFS}/src/sieffs_store.c
	recovery/board.c
	recovery/cache.c
	recovery/dif.c
	recovery/diskio.c
	recovery/flashing.c
	recovery/font.c
	recovery/fullflash.c
	recovery/lcd.c
	recovery/main.c
	recovery/panels/dcs.c
	recovery/panels/jbt6k71.c
	recovery/panels/l2f50333t.c
	recovery/panels/l5f30007t.c
	recovery/panels/pd161971a.c
	recovery/pasic.c
	recovery/patching.c
	recovery/regions.c
	recovery/reset.c
	recovery/rtc.c
	recovery/sd-dma.c
	recovery/sprite.c
	recovery/storage.c
	recovery/ui.c
	recovery/vkp.c
	src/boot.c
	src/keypad.c
	src/sd.c
	src/watchdog.c
	${PMB887X_LIB_PATH}/../third_party/fatfs/source/ff.c
	${PMB887X_LIB_PATH}/../third_party/fatfs/source/ffunicode.c
	${PMB887X_LIB_PATH}/common/flash/flash-amd.c
	${PMB887X_LIB_PATH}/common/flash/flash-intel.c
	${PMB887X_LIB_PATH}/common/flash/flash.c
	${PMB887X_LIB_PATH}/common/md5/md5.c
	${PMB887X_LIB_PATH}/dmac.c
)
target_compile_definitions(recovery PRIVATE USB_CDC_CONSOLE_ENDPOINTS)
target_include_directories(recovery PRIVATE
	"${SIEFFS}/include" "${SHARED_DIR}" "${PMB887X_LIB_PATH}/../third_party/fatfs/source"
)
target_compile_options(recovery PRIVATE -Os -Wall -Wextra -Werror
	"SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/recovery/ffconf.h")
set_source_files_properties(
	${PMB887X_LIB_PATH}/../third_party/fatfs/source/ff.c
	${PMB887X_LIB_PATH}/../third_party/fatfs/source/ffunicode.c
	PROPERTIES COMPILE_OPTIONS "-Wno-error"
)
target_link_options(recovery PRIVATE -pie -Wl,-z,notext -Wl,--no-dynamic-linker)
target_bsp_setup(recovery BOARD ${EMERGENCY_BOARD} LDSCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/recovery/recovery.ld")
target_link_libraries(recovery PRIVATE pmb887x)
set_property(TARGET recovery APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/recovery/recovery.ld")

set_source_files_properties(
	src/boot.c
	src/keypad.c
	src/sd-pio.c
	src/sd.c
	stub/elf.c
	stub/fat.c
	stub/loader.c
	stub/stub.c
	PROPERTIES COMPILE_OPTIONS -mthumb
)

add_executable(emergency-stub
	src/boot.c
	src/sd-pio.c
	src/sd.c
	stub/elf.c
	stub/entry.S
	stub/fat.c
	stub/loader.c
	stub/stub.c
)
target_include_directories(emergency-stub PRIVATE "${SHARED_DIR}")
target_compile_options(emergency-stub PRIVATE -Os -Wall -Wextra -Werror)
target_bsp_setup(emergency-stub BOARD ${EMERGENCY_BOARD} LDSCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/stub/stub.ld")
target_link_libraries(emergency-stub PRIVATE pmb887x)
set_property(TARGET emergency-stub APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/stub/stub.ld")

add_executable(emergency-serial
	src/boot.c
	src/watchdog.c
	stub/elf.c
	stub/serial-recovery.S
	stub/serial.c
)
target_include_directories(emergency-serial PRIVATE "${SHARED_DIR}")
target_compile_options(emergency-serial PRIVATE -Os -Wall -Wextra -Werror)
target_bsp_setup(emergency-serial BOARD ${EMERGENCY_BOARD} BOOT extram)
target_link_libraries(emergency-serial PRIVATE pmb887x)
add_dependencies(emergency-serial recovery)
set_source_files_properties(stub/serial-recovery.S PROPERTIES
	COMPILE_DEFINITIONS "RECOVERY_ELF=\"${CMAKE_CURRENT_BINARY_DIR}/recovery.elf\""
	OBJECT_DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/recovery.elf")
