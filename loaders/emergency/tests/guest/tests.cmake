set(emergency "${CMAKE_CURRENT_LIST_DIR}/../..")
set(fatfs "${PMB887X_LIB_PATH}/../third_party/fatfs/source")
set(sieffs "${PMB887X_LIB_PATH}/../third_party/sieffs")
set(flash "${PMB887X_LIB_PATH}/common/flash")
set(recovery_flash
	${emergency}/recovery/flashing.c
	${flash}/flash.c ${flash}/flash-intel.c ${flash}/flash-amd.c
	${PMB887X_LIB_PATH}/common/md5/md5.c
)
set(recovery_storage
	${emergency}/recovery/storage.c ${emergency}/recovery/diskio.c ${emergency}/recovery/ffs-disk.c
	${emergency}/recovery/rtc.c ${emergency}/recovery/ui.c ${emergency}/recovery/sprite.c
	${emergency}/recovery/lcd.c ${emergency}/recovery/dif.c
	${emergency}/src/sd.c ${emergency}/src/sd-pio.c
	${sieffs}/src/name_tables.c ${sieffs}/src/sieffs_api.c ${sieffs}/src/sieffs_name.c
	${sieffs}/src/sieffs_object.c ${sieffs}/src/sieffs_store.c
	${fatfs}/ff.c ${fatfs}/ffunicode.c
)

function(add_recovery_test name)
	set(target recovery-${name})
	add_peripheral_test(${target}
		${emergency}/tests/guest/main.c
		${emergency}/tests/guest/${name}.c
		${ARGN}
	)
	target_compile_definitions(${target} PRIVATE TEST_NAME="${target}")
	target_compile_options(${target} PRIVATE -UNDEBUG)
	target_include_directories(${target} PRIVATE ${emergency}/recovery ${emergency}/src)
endfunction()

add_recovery_test(sd ${emergency}/src/sd.c ${emergency}/src/sd-pio.c)
add_recovery_test(elf ${emergency}/stub/elf.c ${emergency}/stub/fat.c ${recovery_flash} ${recovery_storage})
target_include_directories(recovery-elf PRIVATE ${emergency}/stub)
add_recovery_test(flashing ${emergency}/recovery/patching.c ${emergency}/recovery/vkp.c ${recovery_flash} ${recovery_storage})
add_recovery_test(ffs-disk ${recovery_flash} ${recovery_storage})
add_recovery_test(flash-disk ${emergency}/recovery/flash-disk.c ${recovery_flash})
add_recovery_test(vkp ${emergency}/recovery/vkp.c ${PMB887X_LIB_PATH}/common/md5/md5.c)

foreach(target recovery-ffs-disk recovery-flash-disk)
	target_sources(${target} PRIVATE ${emergency}/../flasher89/src/flash-ebu.c)
	target_include_directories(${target} PRIVATE ${emergency}/../flasher89/src)
endforeach()
foreach(target recovery-elf recovery-flashing recovery-ffs-disk recovery-flash-disk)
	target_include_directories(${target} PRIVATE ${fatfs} ${sieffs}/include)
	target_compile_options(${target} PRIVATE -include ${emergency}/recovery/ffconf.h)
	target_link_options(${target} PRIVATE "LINKER:--defsym=_stack_sys=0xB1000000")
endforeach()

foreach(target recovery-sd recovery-elf recovery-flashing)
	set(card "${CMAKE_CURRENT_BINARY_DIR}/${target}.img")
	add_custom_target(${target}-card
		COMMAND truncate -s 0 "${card}"
		COMMAND truncate -s 32M "${card}"
		COMMAND mkfs.fat -F 16 -n RECOVERY "${card}"
		BYPRODUCTS "${card}"
		VERBATIM
	)
	add_dependencies(${target} ${target}-card)
endforeach()
