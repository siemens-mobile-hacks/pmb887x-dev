cmake_minimum_required(VERSION 3.15)

set(CMAKE_TOOLCHAIN_FILE ../lib/toolchain.cmake)

project(unit LANGUAGES C ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)

include(test.cmake)

add_peripheral_test(stm stm/test.c)
add_peripheral_test(stm-clock stm/clock.c cgu/clock.c)
add_peripheral_test(stm-poll stm/poll.c)
add_peripheral_test(cpu-timing cpu/timing.c cpu/timing.S cgu/clock.c)
add_peripheral_test(cpu-mmu-remap cpu/mmu-remap.c)
add_peripheral_test(cpu-cache-type cpu/cache-type.c)
add_peripheral_test(cpu-address-wrap cpu/address-wrap.c)
add_peripheral_test(cpu-alignment cpu/alignment.c)
add_peripheral_test(cpu-psr-mode cpu/psr-mode.c)
set(CPU_JAZELLE_SOURCES cpu/jazelle-unit.c cpu/execute.c cpu/execute.S)
add_peripheral_test(cpu-jazelle-regs cpu/jazelle-regs.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-entry cpu/jazelle-entry.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-configuration cpu/jazelle-configuration.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-abort cpu/jazelle-abort.c cpu/jazelle-patterns.c cpu/mmu.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-irq cpu/jazelle-irq.c cpu/jazelle-patterns.c cpu/interrupt-timer.c cpu/mmu.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-code-write cpu/jazelle-code-write.c cpu/mmu.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-limits cpu/jazelle-limits.c cpu/jazelle-patterns.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-timing cpu/jazelle-timing.c cpu/jazelle-patterns.c cpu/mmu.c ${CPU_JAZELLE_SOURCES})
add_peripheral_test(cpu-jazelle-opcodes cpu/jazelle-opcodes.c ${CPU_JAZELLE_SOURCES})
set(CPU_MOVE_SOURCES cpu/move-unit.c cpu/execute.c cpu/execute.S)
add_peripheral_test(cpu-move cpu/move.c ${CPU_MOVE_SOURCES})
add_peripheral_test(cpu-move-encodings cpu/move-encodings.c ${CPU_MOVE_SOURCES})
add_peripheral_test(cpu-move-faults cpu/move-faults.c cpu/interrupt-timer.c cpu/mmu.c ${CPU_MOVE_SOURCES})
add_peripheral_test(cpu-move-timing cpu/move-timing.c cpu/move-timing.S cpu/mmu.c ${CPU_MOVE_SOURCES})
add_peripheral_test(dmac dmac/test.c)
add_peripheral_test(dmac-clock dmac/clock.c)
add_peripheral_test(dmac-sdram dmac/sdram.c)
add_peripheral_test(eeprom-parser eeprom/test.c eeprom.c)
add_peripheral_test(dsp-lle-core dsp/lle/test.c)
add_peripheral_test(dsp-lle-clock dsp/lle/clock.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-timer-clock dsp/lle/timer-clock.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-boot-timing dsp/lle/boot-timing.c)
add_peripheral_test(dsp-lle-instructions dsp/lle/instructions.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-opcode-aliases dsp/lle/instructions.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-opcode-aliases PRIVATE
	DSP_INSTRUCTION_CASES_INCLUDE="opcode-aliases/instructions-cases.inc"
	DSP_INSTRUCTION_GOLDEN_INCLUDE="opcode-aliases/instructions-golden-packed.inc"
	DSP_INSTRUCTION_GOLDEN_PMB8875_INCLUDE="opcode-aliases/instructions-golden-pmb8875-packed.inc"
	DSP_INSTRUCTION_IMAGES_INCLUDE="opcode-aliases/instructions-images-packed.inc"
	DSP_INSTRUCTION_TEST_TITLE="DSP TeakLite I opcode alias test"
)
add_peripheral_test(dsp-lle-opcode-reserved-modify dsp/lle/instructions.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-opcode-reserved-modify PRIVATE
	DSP_INSTRUCTION_CASES_INCLUDE="opcode-reserved-modify/instructions-cases.inc"
	DSP_INSTRUCTION_GOLDEN_INCLUDE="opcode-reserved-modify/instructions-golden-packed.inc"
	DSP_INSTRUCTION_GOLDEN_PMB8875_INCLUDE="opcode-reserved-modify/instructions-golden-pmb8875-packed.inc"
	DSP_INSTRUCTION_IMAGES_INCLUDE="opcode-reserved-modify/instructions-images-packed.inc"
	DSP_INSTRUCTION_TEST_TITLE="DSP TeakLite I reserved modify function test"
)
add_peripheral_test(dsp-lle-delay-slot-overflow dsp/lle/instructions.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-delay-slot-overflow PRIVATE
	DSP_INSTRUCTION_CASES_INCLUDE="delay-slot-overflow/instructions-cases.inc"
	DSP_INSTRUCTION_GOLDEN_INCLUDE="delay-slot-overflow/instructions-golden-packed.inc"
	DSP_INSTRUCTION_GOLDEN_PMB8875_INCLUDE="delay-slot-overflow/instructions-golden-pmb8875-packed.inc"
	DSP_INSTRUCTION_IMAGES_INCLUDE="delay-slot-overflow/instructions-images-packed.inc"
	DSP_INSTRUCTION_TEST_TITLE="DSP TeakLite I delay slot overflow test"
)
set(DSP_OPCODE_PROBE_FIRST "0x0000" CACHE STRING "First TeakLite opcode included in the raw hardware probe")
set(DSP_OPCODE_PROBE_LAST "0x00FF" CACHE STRING "Last TeakLite opcode included in the raw hardware probe")
add_peripheral_test(dsp-lle-opcode-probe dsp/lle/opcode-probe.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-opcode-probe PRIVATE
	DSP_OPCODE_PROBE_FIRST=${DSP_OPCODE_PROBE_FIRST}
	DSP_OPCODE_PROBE_LAST=${DSP_OPCODE_PROBE_LAST}
)
add_peripheral_test(dsp-lle-opcode-map dsp/lle/opcode-probe.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-opcode-map PRIVATE
	DSP_OPCODE_PROBE_FIRST=0x0000
	DSP_OPCODE_PROBE_LAST=0xFFFF
)
set(DSP_EXPANSION_PROBE_FAMILY_FIRST "0" CACHE STRING "First TeakLite two-word family included in the expansion probe")
set(DSP_EXPANSION_PROBE_FAMILY_LAST "0" CACHE STRING "Last TeakLite two-word family included in the expansion probe")
set(DSP_EXPANSION_PROBE_WORD_FIRST "0x0000" CACHE STRING "First expansion word included in the expansion probe")
set(DSP_EXPANSION_PROBE_WORD_LAST "0x00FF" CACHE STRING "Last expansion word included in the expansion probe")
add_peripheral_test(dsp-lle-expansion-probe dsp/lle/opcode-probe.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-expansion-probe PRIVATE
	DSP_EXPANSION_PROBE=1
	DSP_EXPANSION_PROBE_FAMILY_FIRST=${DSP_EXPANSION_PROBE_FAMILY_FIRST}
	DSP_EXPANSION_PROBE_FAMILY_LAST=${DSP_EXPANSION_PROBE_FAMILY_LAST}
	DSP_EXPANSION_PROBE_WORD_FIRST=${DSP_EXPANSION_PROBE_WORD_FIRST}
	DSP_EXPANSION_PROBE_WORD_LAST=${DSP_EXPANSION_PROBE_WORD_LAST}
)
foreach(family RANGE 18)
	add_peripheral_test(dsp-lle-expansion-map-${family} dsp/lle/opcode-probe.c dsp/dsp-hw.c)
	target_compile_definitions(dsp-lle-expansion-map-${family} PRIVATE
		DSP_EXPANSION_PROBE=1
		DSP_EXPANSION_PROBE_FAMILY_FIRST=${family}
		DSP_EXPANSION_PROBE_FAMILY_LAST=${family}
		DSP_EXPANSION_PROBE_WORD_FIRST=0x0000
		DSP_EXPANSION_PROBE_WORD_LAST=0xFFFF
	)
endforeach()
add_peripheral_test(dsp-lle-irqs dsp/lle/irqs.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-mask-rom-commands dsp/lle/commands.c dsp/dsp-hw.c)
add_peripheral_test(dsp-hle-runtime-firmware dsp/hle/runtime-firmware.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-hle-runtime-transport dsp/hle/runtime-transport.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-hle-runtime-notifications dsp/hle/runtime-notifications.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-hle-runtime-semaphores dsp/hle/runtime-semaphores.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-hle-runtime-idle dsp/hle/runtime-idle.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-shared-memory-latency dsp/shared-memory-latency.c dsp/dsp-hw.c)
add_peripheral_test(dsp-shared-memory-access dsp/shared-memory-access.c dsp/dsp-hw.c)
set(DSP_AUDIO_SOURCES
	dsp/audio/board/siemens/commands.c
	dsp/audio/board/siemens/siemens.c
	dsp/audio/pcm.c
	dsp/audio/tone.c
	dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
string(REPLACE "-" "_" board_header "${BOARD}")
file(STRINGS "${PMB887X_LIB_PATH}/gen/board_${board_header}.h" board_audio_script REGEX "^#define BOARD_AUDIO_SCRIPT ")
if(board_audio_script)
	add_peripheral_test(dsp-hle-i2s-playback dsp/audio/i2s-playback/test.c ati/common/ati.c
		ati/common/ati-board.c ${DSP_AUDIO_SOURCES})
	target_link_libraries(dsp-hle-i2s-playback PRIVATE pmb887x_siemens)
endif()
add_peripheral_test(dsp-hle-mic-record dsp/audio/mic-record/test.c dsp/audio/level.c dsp/audio/recorder.c
	dsp/audio/ima-adpcm.c dsp/audio/board/apoxi/apoxi.c ${DSP_AUDIO_SOURCES})
target_link_libraries(dsp-hle-mic-record PRIVATE pmb887x_siemens m)
add_peripheral_test(dsp-hle-pmic-mic dsp/audio/pmic-mic/test.c dsp/audio/level.c dsp/audio/recorder.c
	dsp/audio/ima-adpcm.c dsp/audio/board/apoxi/apoxi.c ${DSP_AUDIO_SOURCES})
target_link_libraries(dsp-hle-pmic-mic PRIVATE pmb887x_siemens m)
if(BOARD STREQUAL "siemens-el71")
	add_peripheral_test(dsp-hle-afe-playback dsp/audio/afe-playback/test.c ${DSP_AUDIO_SOURCES})
	target_link_libraries(dsp-hle-afe-playback PRIVATE pmb887x_siemens)
endif()
add_peripheral_test(dsp-hle-startup-transport dsp/hle/startup-transport.c dsp/runtime.c dsp/hle/user-rom.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-peripheral-map dsp/lle/peripheral-map.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-peripherals-registers dsp/lle/safe-peripherals.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-benchmark dsp/lle/benchmark.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-irq-shared-benchmark dsp/lle/irq-shared-benchmark.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interface-concurrency dsp/lle/interface-concurrency.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-timers-functional dsp/lle/timers-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-mcs-functional dsp/lle/mcs-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-delay-slot-functional dsp/lle/delay-slot-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interrupt-functional dsp/lle/interrupt-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interrupt-block-repeat dsp/lle/interrupt-block-repeat.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-modulo-update dsp/lle/modulo-update.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interrupt-repeat dsp/lle/interrupt-repeat.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interrupt-window dsp/lle/interrupt-window.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-pc-write dsp/lle/pc-write.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-block-repeat-control dsp/lle/block-repeat-control.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-block-repeat-limits dsp/lle/block-repeat-limits.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-self-modifying dsp/lle/self-modifying.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-repeat-contents dsp/lle/repeat-contents.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-core-time dsp/lle/core-time.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-clock-domains dsp/lle/clock-domains.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-interrupt-sources dsp/lle/interrupt-sources.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-ssc-functional dsp/lle/ssc-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-cipher-functional dsp/lle/cipher-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-cipher-a53-vectors dsp/lle/cipher-a53-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-cipher-kgcore-vectors dsp/lle/cipher-kgcore-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-channel-decoder-functional dsp/lle/channel-decoder-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-channel-decoder-vectors dsp/lle/channel-decoder-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-sch-decoder-vectors dsp/lle/sch-decoder-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-functional dsp/lle/equalizer-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-vectors dsp/lle/equalizer-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-gmsk-vectors dsp/lle/equalizer-gmsk-vectors.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-output dsp/lle/equalizer-output.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-burst dsp/lle/equalizer-burst.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-equalizer-sch-replay dsp/lle/equalizer-sch-replay.c dsp/dsp-hw.c)
foreach(I2S_INSTANCE RANGE 1 3)
	add_peripheral_test(dsp-lle-i2s${I2S_INSTANCE}-functional dsp/lle/i2s-functional.c dsp/dsp-hw.c)
	target_compile_definitions(dsp-lle-i2s${I2S_INSTANCE}-functional PRIVATE I2S_INSTANCE=${I2S_INSTANCE})
endforeach()
foreach(I2S_INSTANCE RANGE 1 2)
	add_peripheral_test(dsp-lle-i2s${I2S_INSTANCE}-clock-select dsp/lle/i2s-clock-select.c dsp/dsp-hw.c)
	target_compile_definitions(dsp-lle-i2s${I2S_INSTANCE}-clock-select PRIVATE I2S_INSTANCE=${I2S_INSTANCE})
endforeach()
add_peripheral_test(dsp-lle-i2s1-pcm-rate dsp/lle/i2s-pcm-rate.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-afe-functional dsp/lle/afe-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-afe-tx-pacing dsp/lle/afe-tx-pacing.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-afe-mic dsp/lle/afe-mic.c dsp/audio/level.c dsp/dsp-hw.c)
target_link_libraries(dsp-lle-afe-mic PRIVATE m)
add_peripheral_test(dsp-lle-modulator-functional dsp/lle/modulator-functional.c dsp/dsp-hw.c tpu/tpu-hw.c)
add_peripheral_test(dsp-lle-modulator-clock dsp/lle/modulator-clock.c dsp/dsp-hw.c tpu/tpu-hw.c)
add_peripheral_test(dsp-lle-baseband-functional dsp/lle/baseband-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-baseband-window dsp/lle/baseband-window.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-tpu-events dsp/lle/tpu-events.c dsp/dsp-hw.c tpu/tpu-hw.c)
add_peripheral_test(dsp-lle-tpu-bb-events dsp/lle/tpu-bb-events.c dsp/dsp-hw.c)
add_peripheral_test(
	dsp-hle-gsm-channel-scan
	dsp/hle/gsm-channel-scan.c
	dsp/hle/gsm-l1/gsm-l1.c
	dsp/hle/gsm-l1/board/siemens-x85.c
	dsp/hle/gsm-l1/board/hd155153np.c
	dsp/runtime.c
	dsp/hle/user-rom.c
	dsp/dsp-hw.c
	eeprom.c
)
add_peripheral_test(dsp-lle-boot-state dsp/lle/boot-state.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-control-functional dsp/lle/dsp-control-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-program-banks dsp/lle/program-banks.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-data-ram dsp/lle/data-ram.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-data-map dsp/lle/data-map.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-io-functional dsp/lle/dsp-io-functional.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-rom-dump dsp/lle/rom-dump.c dsp/dsp-hw.c)
add_peripheral_test(dsp-lle-data-rom-dump dsp/lle/rom-dump.c dsp/dsp-hw.c)
target_compile_definitions(dsp-lle-data-rom-dump PRIVATE DSP_DUMP_DATA_ROM=1)
add_peripheral_test(ebu ebu/test.c ebu/dma.c)
add_peripheral_test(ebu-flash ebu/flash.c ebu/dma.c cfi/cfi.c)
add_peripheral_test(ebu-clock ebu/clock.c cgu/clock.c)
add_peripheral_test(gpio gpio/test.c)
add_peripheral_test(gpio-mon gpio/monitor.c)
add_peripheral_test(gpio-mon-reset gpio/monitor.c)
target_compile_definitions(gpio-mon-reset PRIVATE GPIO_MON_RESET_PROBE=1)
add_peripheral_test(gprscu gprscu/test.c)
add_peripheral_test(keypad keypad/test.c)
add_peripheral_test(keypad-scan keypad/scan.c)
add_peripheral_test(mod mod/test.c)
add_peripheral_test(mod-byte-access mod/byte-access.c)
add_peripheral_test(mod-clc mod/clc.c)
add_peripheral_test(mod-sleep-request mod/sleep-request.c sccu/sccu-hw.c)
add_peripheral_test(mod-sleep-modules mod/sleep-modules.c sccu/sccu-hw.c dsp/dsp-hw.c)
add_peripheral_test(mmicif mmicif/test.c mmicif/host.c)
add_peripheral_test(mmicif-dma mmicif/dma.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-host ati/host/host.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-bus-modes ati/host/bus-modes.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-control-bits ati/host/control-bits.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-soft-reset ati/host/soft-reset.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-clock ati/clock/clock.c ati/clock/clock-test.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-clock-dividers ati/clock/dividers.c ati/clock/clock-test.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-power ati/power/power.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-power-modes ati/power/modes.c ati/clock/clock-test.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-suspend ati/power/suspend.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-gpio ati/gpio/gpio.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-gpio-functions ati/gpio/functions.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-gpio-interrupts ati/gpio/interrupts.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-panel-signals ati/gpio/panel-signals.c ati/dsp/waveform.c ati/dsp/monitor.c ati/common/ati.c
	ati/common/ati-board.c)
add_peripheral_test(ati-lcd-pads ati/gpio/lcd-pads.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-i2c ati/i2c/i2c.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-i2c-limits
	ati/i2c/limits.c
	ati/common/camera.c
	ati/common/ati.c
	ati/common/ati-board.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(ati-hang ati/2d/hang.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-sd ati/sd/sd.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-cp-me ati/cp-me/cp-me.c ati/common/cp.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dma ati/dma/dma.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-cp-registers ati/cp-ring/registers.c ati/common/cp.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-cp-ring
	ati/cp-ring/cp-ring.c
	ati/image-path/image-path.c
	ati/common/cp.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(
	ati-irq
	ati/irq/irq.c
	ati/common/cp.c
	ati/common/camera.c
	ati/common/ati.c
	ati/common/ati-board.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(ati-irq-media ati/irq/media-sources.c ati/image-path/image-path.c ati/common/panel-stream.c ati/common/camera.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-timing ati/timing/timing.c ati/common/cp.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-timer ati/timing/timer.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d ati/2d/2d.c ati/2d/2d-surface.c ati/2d/2d-raster.c ati/2d/2d-blit.c ati/2d/2d-e2.c ati/2d/2d-queue.c ati/2d/2d-pm4.c ati/common/cp.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-memory ati/memory/memory.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d-geometry ati/2d/2d-geometry.c ati/2d/2d-surface.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d-rop ati/2d/rop.c ati/2d/2d-surface.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d-brush ati/2d/brush.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d-registers ati/2d/2d-registers.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-e2-control ati/2d/e2-control.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-2d-time ati/timing/2d-time.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-display ati/display/display.c ati/common/cp.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-cli ati/cli/cli.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-bypass ati/bypass/bypass.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-bypass-route
	ati/bypass/route.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-vip
	ati/vip/vip.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(
	ati-vip-window
	ati/vip/window.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(
	ati-vip-port
	ati/vip/port.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(
	ati-flash
	ati/vip/flash.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(ati-image-path-sizes ati/image-path/sizes.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-image-path-coefficients ati/image-path/coefficients.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-image-path-control ati/image-path/control.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-image-path-formats ati/image-path/formats.c ati/image-path/reference.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-image-path-buffers ati/image-path/buffers.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-image-path-scaler ati/image-path/scaler.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-image-path-camera
	ati/image-path/camera-buffers.c
	ati/image-path/image-path.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(
	ati-video-pipe
	ati/image-path/video-pipe.c
	ati/image-path/image-path.c
	ati/dsp/monitor.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(ati-image-path-encoder ati/image-path/encoder.c ati/image-path/image-path.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-media ati/media/media.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-vadsp ati/media/vadsp.c ati/media/audio-kernel.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-video-encoder ati/media/video-encoder.c ati/media/video-kernel.c ati/image-path/image-path.c
	ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-camera-encoder
	ati/media/camera-encoder.c
	ati/media/video-kernel.c
	ati/image-path/image-path.c
	ati/dsp/monitor.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/camera.c
	camera/camera-sensor.c
	camera/ov9650.c
	camera/mt9m111.c
)
add_peripheral_test(ati-av-sync ati/media/av-sync.c ati/common/ati.c ati/common/ati-board.c dsp/dsp-hw.c)
add_peripheral_test(ati-audio-decoder ati/media/audio-decoder.c ati/media/audio-kernel.c ati/common/ati.c
	ati/common/ati-board.c)
add_peripheral_test(ati-audio ati/audio/audio.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-audio-loopback ati/audio/loopback.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-audio-ssi ati/audio/ssi-loopback.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-audio-input ati/audio/input.c ati/common/ati.c ati/common/ati-board.c ${DSP_AUDIO_SOURCES})
target_link_libraries(ati-audio-input PRIVATE pmb887x_siemens)
add_peripheral_test(ati-audio-microphone ati/audio/microphone.c ati/common/ati.c ati/common/ati-board.c
	dsp/audio/level.c dsp/audio/recorder.c dsp/audio/ima-adpcm.c dsp/audio/board/apoxi/apoxi.c ${DSP_AUDIO_SOURCES})
target_link_libraries(ati-audio-microphone PRIVATE pmb887x_siemens m)
add_peripheral_test(ati-audio-output ati/audio/output.c ati/common/ati.c ati/common/ati-board.c dsp/dsp-hw.c)
target_link_libraries(ati-audio-output PRIVATE pmb887x_siemens)
add_peripheral_test(ati-audio-route ati/audio/route.c ati/common/ati.c ati/common/ati-board.c ${DSP_AUDIO_SOURCES})
target_link_libraries(ati-audio-route PRIVATE pmb887x_siemens)
add_peripheral_test(ati-dsp-boot ati/dsp/boot.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-memory ati/dsp/memory.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-image-base ati/dsp/image-base.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-control ati/dsp/control.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-debug-registers ati/dsp/debug-registers.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-irq ati/dsp/irq.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-isa ati/dsp/isa.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-exceptions ati/dsp/exceptions.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-flow ati/dsp/flow.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-cache ati/dsp/cache.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-cache-lines ati/dsp/cache-lines.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-timing ati/dsp/timing.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-hifi ati/dsp/hifi.c ati/dsp/hifi-model.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-benchmark ati/dsp/benchmark.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(ati-dsp-opcode-map ati/dsp/opcode-map.c ati/dsp/xtensa-model.c ati/dsp/hifi-model.c ati/dsp/monitor.c ati/common/ati.c ati/common/ati-board.c)
set(ATI_DSP_CASE_SOURCES
	ati/dsp/cases/case-runner.c
	ati/dsp/cases/case-stream.c
	ati/dsp/monitor.c
	ati/common/ati.c
	ati/common/ati-board.c
)
foreach(CORPUS instructions hifi-instructions windows loops special-registers debug sequences self-modifying)
	add_peripheral_test(ati-dsp-${CORPUS} ati/dsp/cases/cases.c ${ATI_DSP_CASE_SOURCES})
	target_compile_definitions(ati-dsp-${CORPUS} PRIVATE
		DSP_CASES_INCLUDE="ati/dsp/cases/${CORPUS}-cases.inc"
		DSP_CASES_GOLDEN_INCLUDE="ati/dsp/cases/${CORPUS}-golden.inc"
		DSP_CASES_TITLE="ATI media DSP cases: ${CORPUS}"
	)
endforeach()
add_peripheral_test(ati-dsp-interrupt-points ati/dsp/cases/interrupt-points.c ${ATI_DSP_CASE_SOURCES})
add_peripheral_test(ati-dsp-reach ati/dsp/cases/reach.c ${ATI_DSP_CASE_SOURCES})
add_peripheral_test(
	ati-tft-cli
	ati/tft-cli/tft-cli.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-cursor
	ati/cursor/cursor.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-graphic
	ati/layers/graphic.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-gamma
	ati/layers/gamma.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-overlay
	ati/layers/overlay.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-display-debug
	ati/layers/debug.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-overlay-queue
	ati/layers/overlay-queue.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-overlay-scale
	ati/layers/overlay-scale.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-overlay-key
	ati/layers/overlay-key.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-cli-byte-order
	ati/cli/byte-order.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-cli-image-trigger
	ati/cli/image-trigger.c
	ati/image-path/image-path.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-cli-waveform
	ati/cli/waveform.c
	ati/dsp/monitor.c
	ati/dsp/waveform.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-tft-cli-waveform
	ati/tft-cli/waveform.c
	ati/dsp/monitor.c
	ati/dsp/waveform.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-lcd-format
	ati/tft-cli/lcd-format.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-frame-prefix
	ati/tft-cli/prefix.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(
	ati-overlay-buffers
	ati/layers/overlay-buffers.c
	ati/image-path/image-path.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(ati-crtc ati/crtc/crtc.c ati/common/ati.c ati/common/ati-board.c)
add_peripheral_test(
	ati-crtc-waveform
	ati/crtc/waveform.c
	ati/dsp/monitor.c
	ati/dsp/waveform.c
	ati/common/ati.c
	ati/common/ati-board.c
)
add_peripheral_test(
	ati-latch
	ati/layers/latch.c
	ati/layers/layers.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	ati/common/panel-stream.c
	lcd/pcf8882.c
)
add_peripheral_test(scu scu/test.c scu/watchdog.c)
add_peripheral_test(scu-id scu/id.c)
add_peripheral_test(scu-reset scu/reset.c scu/watchdog.c)
add_peripheral_test(scu-wdt-reset scu/wdt-reset.c scu/watchdog.c)
add_peripheral_test(scu-wdt-clock scu/wdt-clock.c scu/watchdog.c cgu/clock.c)
add_peripheral_test(adc adc/test.c)
add_peripheral_test(adc-timing adc/timing.c cgu/clock.c)
add_peripheral_test(adc-modes adc/modes.c adc/measure.c)
add_peripheral_test(adc-trigger adc/trigger.c adc/measure.c tpu/tpu-hw.c)
add_peripheral_test(afc afc/test.c)
add_peripheral_test(cgu-ahb cgu/ahb.c cgu/clock.c cgu/measure.S)
add_peripheral_test(cgu-pll cgu/pll.c)
add_peripheral_test(cgu-fsys cgu/fsys.c cgu/clock.c)
add_peripheral_test(cgu-fpi1 cgu/fpi1.c cgu/clock.c)
add_peripheral_test(cgu-fpi2 cgu/fpi2.c cgu/clock.c)
add_peripheral_test(cgu-cpu cgu/cpu.c)
add_peripheral_test(capcom capcom/test.c)
add_peripheral_test(capcom-capture capcom/capture.c)
add_peripheral_test(capcom-compare capcom/compare.c)
add_peripheral_test(capcom-interrupts capcom/interrupts.c)
add_peripheral_test(capcom-clock capcom/clock.c cgu/clock.c)
add_peripheral_test(capcom-pwm capcom/pwm.c)
add_peripheral_test(rtc rtc/test.c)
add_peripheral_test(rtc-clock rtc/clock.c)
add_peripheral_test(rtc-retention rtc/retention.c)
add_peripheral_test(vic vic/test.c)
add_peripheral_test(gptu gptu/test.c)
add_peripheral_test(gptu-firmware gptu/firmware.c)
add_peripheral_test(gptu-interrupts gptu/interrupts.c)
add_peripheral_test(gptu-clock gptu/clock.c cgu/clock.c)
add_peripheral_test(gptu-reload gptu/reload.c cgu/clock.c)
add_peripheral_test(sccu sccu/test.c)
add_peripheral_test(sccu-calibration sccu/calibration.c sccu/sccu-hw.c cgu/clock.c)
add_peripheral_test(sccu-clock sccu/clock.c cgu/clock.c)
add_peripheral_test(sccu-tpu sccu/tpu.c sccu/sccu-hw.c)
add_peripheral_test(sccu-standby sccu/standby.c sccu/sccu-hw.c)
add_peripheral_test(sccu-wakeup sccu/wakeup.c sccu/sccu-hw.c)
add_peripheral_test(tpu tpu/test.c)
add_peripheral_test(tpu-gp tpu/gp.c)
add_peripheral_test(tpu-ram tpu/ram.c)
add_peripheral_test(tpu-rf-ssc tpu/rf-ssc.c dsp/rf-ssc-tcm.c dsp/rf-ssc-tcm.S)
add_peripheral_test(tpu-rf-ssc-timing tpu/rf-ssc-timing.c)
add_peripheral_test(tpu-baseband-clock tpu/baseband-clock.c dsp/dsp-hw.c cgu/clock.c)
add_peripheral_test(tpu-frame-timing tpu/frame-timing.c)
add_peripheral_test(tcm tcm/test.c tcm/execution.S)
add_peripheral_test(mmci-clock mmci/clock.c cgu/clock.c)
add_peripheral_test(mmci-interrupts mmci/interrupts.c)
add_peripheral_test(mmci-sdcard mmci/sdcard.c)
add_peripheral_test(mmci-mmc-capacity mmci/sdcard.c)
target_compile_definitions(mmci-mmc-capacity PRIVATE TEST_MMC_CAPACITY=1)
add_peripheral_test(mmci-mmc-registers mmci/sdcard.c)
target_compile_definitions(mmci-mmc-registers PRIVATE TEST_MMC_REGISTERS=1)
add_peripheral_test(mmci-write mmci/sdcard.c)
target_compile_definitions(mmci-write PRIVATE TEST_WRITE=1)
add_peripheral_test(mmci-protection mmci/sdcard.c)
target_compile_definitions(mmci-protection PRIVATE TEST_PROTECTION=1)
add_peripheral_test(mmci-force-erase mmci/sdcard.c)
target_compile_definitions(mmci-force-erase PRIVATE TEST_FORCE_ERASE=1)
add_peripheral_test(mmci-dma mmci/dma.c)
add_peripheral_test(mmci-benchmark mmci/benchmark.c)
add_peripheral_test(mmci-benchmark-write mmci/benchmark.c)
target_compile_definitions(mmci-benchmark-write PRIVATE BENCHMARK_WRITES=1)
add_peripheral_test(usif usif/test.c usif/usif.c)
add_peripheral_test(usif-dma usif/test-dma.c usif/usif.c)
add_peripheral_test(usif-clock usif/clock.c)
add_peripheral_test(uart-serial usart/serial.c)
add_peripheral_test(usif-serial usif/serial.c cgu/clock.c)
add_peripheral_test(usb usb/test.c cgu/clock.c)
add_peripheral_test(usb-clock usb/clock.c cgu/clock.c)
add_peripheral_test(usb-ep0-32 usb/ep0.c usb/device.c)
target_compile_definitions(usb-ep0-32 PRIVATE EP0_SIZE=32)
add_peripheral_test(usb-ep0 usb/ep0.c usb/device.c)
target_compile_definitions(usb-ep0 PRIVATE EP0_SIZE=64)
add_peripheral_test(usb-enumeration usb/enumeration.c usb/device.c)
target_compile_definitions(usb-enumeration PRIVATE EP0_SIZE=64)
add_peripheral_test(usb-bulk usb/bulk.c usb/device.c)
add_peripheral_test(usb-bus usb/bus.c usb/device.c)
add_peripheral_test(usb-irq usb/irq.c usb/device.c)
add_peripheral_test(usb-stall usb/stall.c usb/device.c)
add_peripheral_test(usb-toggle usb/toggle.c usb/device.c)
add_peripheral_test(usb-fifo usb/fifo.c usb/device.c)
add_peripheral_test(usb-dma-in usb/dma-in.c usb/dma.c usb/device.c)
add_peripheral_test(usb-dma-out usb/dma-out.c usb/dma.c usb/device.c)
add_peripheral_test(usb-dma-irq usb/dma-irq.c usb/device.c)
add_peripheral_test(usb-endpoints usb/endpoints.c usb/device.c)
add_peripheral_test(usb-cdc-acm usb/cdc-acm.c usb/device.c ../lib/usb-cdc-acm.c cgu/clock.c)
target_compile_definitions(usb-cdc-acm PRIVATE USB_CDC_CONSOLE_ENDPOINTS)
add_peripheral_test(i2c-v1 i2c-v1/test.c i2c-v1/i2c-v1.c)
add_peripheral_test(i2c-v1-clock i2c-v1/clock.c cgu/clock.c)
add_peripheral_test(i2c-v1-lib-read i2c-v1/lib-read.c)
add_peripheral_test(i2c-v2 i2c-v2/test.c i2c-v2/i2c-v2.c i2c-v2/driver.c)
add_peripheral_test(i2c-v2-dma i2c-v2/test-dma.c i2c-v2/i2c-v2.c i2c-v2/driver.c)
add_peripheral_test(i2c-v2-timing i2c-v2/timing.c i2c-v2/driver.c)
add_peripheral_test(i2c-v2-clock i2c-v2/clock.c i2c-v2/driver.c cgu/clock.c)
add_peripheral_test(pmic-d1094xx pmic-d1094xx/test.c)
add_peripheral_test(pmic-interrupt pmic-d1094xx/interrupt.c)
add_peripheral_test(pmic-poweroff pmic-d1094xx/poweroff.c)
if(BOARD STREQUAL "siemens-e71")
	add_peripheral_test(pmic-click pmic-d1094xx/click.c)
	add_peripheral_test(pmic-dac pmic-d1094xx/dac.c ${DSP_AUDIO_SOURCES})
	target_link_libraries(pmic-dac PRIVATE pmb887x_siemens)
	add_peripheral_test(pmic-ringer pmic-d1094xx/ringer.c)
endif()
foreach(code RANGE 0 3)
	add_peripheral_test(pmic-watchdog-${code} pmic-d1094xx/watchdog.c)
	target_compile_definitions(pmic-watchdog-${code} PRIVATE TIMEOUT_CODE=${code})
endforeach()
foreach(code 0 1)
	add_peripheral_test(pmic-watchdog-change-${code} pmic-d1094xx/watchdog.c)
	target_compile_definitions(pmic-watchdog-change-${code} PRIVATE TIMEOUT_CODE=${code} CHANGE_PERIOD)
endforeach()
foreach(code 0 3)
	add_peripheral_test(pmic-watchdog-min-${code} pmic-d1094xx/watchdog.c)
	target_compile_definitions(pmic-watchdog-min-${code} PRIVATE TIMEOUT_CODE=${code} EARLY_EDGE)
endforeach()
add_peripheral_test(pmic-pmb681x pmic-pmb681x/test.c)
add_peripheral_test(i2c-fm-radio i2c-fm-radio/test.c)
add_peripheral_test(cif cif/test.c)
set(CIF_CAMERA_SOURCES cif/cif.c cif/camera.c cif/camera-board.c camera/camera-sensor.c camera/ov9650.c camera/mt9m111.c cgu/clock.c)
add_peripheral_test(cif-clock cif/clock.c ${CIF_CAMERA_SOURCES})
add_peripheral_test(cif-camera cif/camera-test.c ${CIF_CAMERA_SOURCES})
add_peripheral_test(cif-irq cif/irq.c ${CIF_CAMERA_SOURCES})
add_peripheral_test(cif-control cif/control.c ${CIF_CAMERA_SOURCES})
add_peripheral_test(cif-format cif/format.c ${CIF_CAMERA_SOURCES})
add_peripheral_test(cif-input cif/input.c ${CIF_CAMERA_SOURCES})
if(BOARD STREQUAL "siemens-el71" OR BOARD STREQUAL "siemens-e71")
	set(BT_SOURCES bt/test.c bt/hci.c bt/h4.c bt/brf6150.c bt/brf6150-script.S bt/siemens.c)
	set_source_files_properties(bt/brf6150-script.S PROPERTIES
		COMPILE_OPTIONS "-Wa,-I${CMAKE_CURRENT_SOURCE_DIR}/.."
		OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../rom/bt/brf6150/init-v007.bts")
	add_peripheral_test(bt-init ${BT_SOURCES} bt/init.c)
	add_peripheral_test(bt-settings ${BT_SOURCES} bt/settings.c)
	add_peripheral_test(bt-power ${BT_SOURCES} bt/power.c)
	add_peripheral_test(bt ${BT_SOURCES} bt/inquiry.c bt/discovery.c)
	add_peripheral_test(bt-host ${BT_SOURCES} bt/inquiry.c bt/discovery.c)
	add_peripheral_test(bt-hcill ${BT_SOURCES} bt/hcill.c bt/acl.c)
	add_peripheral_test(bt-incoming ${BT_SOURCES} bt/hcill.c bt/acl.c)
	target_compile_definitions(bt-incoming PRIVATE BT_INCOMING)
	set(BT_LINK_SOURCES ${BT_SOURCES} bt/acl.c bt/link.c)
	set(BT_HFP_SOURCES ${BT_LINK_SOURCES} bt/l2cap.c bt/rfcomm.c bt/sdp.c bt/hfp.c)
	add_peripheral_test(bt-acl ${BT_LINK_SOURCES} bt/connect.c)
	add_peripheral_test(bt-reset ${BT_SOURCES} bt/acl.c bt/reset.c)
	add_peripheral_test(bt-sco ${BT_HFP_SOURCES} bt/sco.c)
	add_peripheral_test(bt-sco-route ${BT_HFP_SOURCES} bt/sco-route.c dsp/audio/level.c dsp/audio/recorder.c
		dsp/audio/ima-adpcm.c ${DSP_AUDIO_SOURCES})
	target_link_libraries(bt-sco-route PRIVATE pmb887x_siemens m)
	add_peripheral_test(bt-pair ${BT_SOURCES} bt/acl.c bt/pair.c)
	add_peripheral_test(bt-auth ${BT_LINK_SOURCES} bt/auth.c)
	add_peripheral_test(bt-policy ${BT_LINK_SOURCES} bt/policy.c)
	add_peripheral_test(bt-remote ${BT_LINK_SOURCES} bt/remote.c)
	add_peripheral_test(bt-l2cap ${BT_LINK_SOURCES} bt/l2cap.c bt/data.c)
	add_peripheral_test(bt-flow-control ${BT_LINK_SOURCES} bt/l2cap.c bt/data.c)
	add_peripheral_test(bt-host-flow-control ${BT_LINK_SOURCES} bt/l2cap.c bt/data.c)
	add_peripheral_test(bt-rfcomm ${BT_LINK_SOURCES} bt/l2cap.c bt/rfcomm.c bt/rfcomm-transfer.c)
	target_compile_definitions(bt-flow-control PRIVATE BT_FLOW_CONTROL)
	target_compile_definitions(bt-host-flow-control PRIVATE BT_HOST_FLOW_CONTROL)
	target_compile_definitions(bt-host PRIVATE BT_HOST)
endif()
add_peripheral_test(ssc ssc/test.c ssc/ssc.c)
add_peripheral_test(ssc-status ssc/status.c)
add_peripheral_test(ssc-clock ssc/clock.c cgu/clock.c)
add_peripheral_test(ssc-dma ssc/test-dma.c ssc/ssc.c)
add_peripheral_test(dif-v1 dif-v1/test.c dif-v1/dif-v1.c dif-v1/common.c)
add_peripheral_test(dif-v1-status dif-v1/status.c)
add_peripheral_test(dif-v1-dma dif-v1/test-dma.c dif-v1/dma.c dif-v1/common.c)
add_peripheral_test(dif-v1-clock dif-v1/clock.c dif-v1/common.c cgu/clock.c)
add_peripheral_test(
	dif-v1-lcd
	dif-v1/lcd.c
	dif-v1/lcd-board.c
	dif-v1/lcd-transport.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
	lcd/lcd-controller-test.c
	lcd/pcf8882.c
	lcd/ssd1286.c
)
add_peripheral_test(
	dif-v1-lcd-if
	dif-v1/lcd-if.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d-memory
	s1d/memory/memory.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d-i2c
	s1d/i2c/i2c.c
	camera/camera-sensor.c
	camera/mt9m111.c
	camera/ov9650.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-camera.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-i2c.c
)
add_peripheral_test(
	s1d13732-host
	s1d/s1d13732/host/host.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-memory-port
	s1d/s1d13732/memory-port/memory-port.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-clock
	s1d/s1d13732/clock/clock.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-rgb.c
)
add_peripheral_test(
	s1d13732-irq
	s1d/s1d13732/irq/irq.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-rgb.c
)
add_peripheral_test(
	s1d13732-gpio
	s1d/s1d13732/gpio/gpio.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-bypass
	s1d/s1d13732/bypass/bypass.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-serial-bypass
	s1d/s1d13732/serial-bypass/serial-bypass.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-lcd-if
	s1d/s1d13732/lcd-if/lcd-if.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-display
	s1d/s1d13732/display/display.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-capture.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-resizer
	s1d/s1d13732/resizer/resizer.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-capture.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-yuv.c
)
add_peripheral_test(
	s1d13732-yuv
	s1d/s1d13732/yuv/yuv.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-capture.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-yuv.c
)
add_peripheral_test(
	s1d13732-bitblt
	s1d/s1d13732/bitblt/bitblt.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-host.c
)
add_peripheral_test(
	s1d13732-jpeg
	s1d/s1d13732/jpeg/jpeg.c
	s1d/common/jpeg-file.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-capture.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-jpeg.c
	s1d/s1d13732/common/s1d13732-yuv.c
)
add_peripheral_test(
	s1d13732-i2c
	s1d/s1d13732/i2c/i2c.c
	camera/camera-sensor.c
	camera/mt9m111.c
	camera/ov9650.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-camera.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-i2c.c
)
add_peripheral_test(
	s1d13732-camera
	s1d/s1d13732/camera/camera.c
	camera/camera-sensor.c
	camera/mt9m111.c
	camera/ov9650.c
	s1d/common/jpeg-file.c
	s1d/s1d13732/common/s1d13732-board.c
	s1d/s1d13732/common/s1d13732-camera.c
	s1d/s1d13732/common/s1d13732-capture.c
	s1d/s1d13732/common/s1d13732-host.c
	s1d/s1d13732/common/s1d13732-i2c.c
	s1d/s1d13732/common/s1d13732-jpeg.c
)
add_peripheral_test(usart usart/test.c usart/usart.c)
add_peripheral_test(usart-dma usart/test-dma.c usart/usart.c)
add_peripheral_test(usart-dma-requests usart/dma-requests.c)
add_peripheral_test(usart-clock usart/clock.c cgu/clock.c)
add_peripheral_test(usart-autobaud usart/autobaud.c)
add_peripheral_test(usart-host-rx usart/host-rx.c)
add_peripheral_test(usart-irq-rx usart/irq-rx.c)
add_peripheral_test(usart-rx-level usart/rx-level.c)
add_peripheral_test(usart-break usart/break.c)
add_peripheral_test(usart-flow-control usart/flow-control.c)
add_peripheral_test(usart-txd-level usart/txd-level.c)
add_peripheral_test(usart-requests usart/requests.c)
add_peripheral_test(usart-line-control usart/line-control.c)
add_peripheral_test(usart-errors usart/errors.c)
add_peripheral_test(dif-v2 dif-v2/test.c dif-v2/dif-v2.c)
add_peripheral_test(dif-v2-dma dif-v2/test-dma.c dif-v2/dif-v2.c)
add_peripheral_test(dif-v2-txbreq dif-v2/txbreq.c)
add_peripheral_test(dif-v2-timings dif-v2/test-timings.c dif-v2/bus-timing.c cgu/clock.c)
add_peripheral_test(dif-v2-clock dif-v2/clock.c dif-v2/bus-timing.c cgu/clock.c)
add_peripheral_test(
	dif-v2-lcd
	dif-v2/lcd-test.c
	dif-v2/lcd-board.c
	dif-v2/lcd-transport.c
	dif-v2/lcd-transport-ati.c
	ati/common/ati.c
	ati/common/ati-board.c
	lcd/lcd-controller-test.c
	lcd/pcf8882.c
	lcd/lcd-controller.c
	lcd/r61505.c
	lcd/l5f30539p00.c
	lcd/jbt6k71.c
)
add_peripheral_test(
	dif-v2-lcd-if
	dif-v2/lcd.c
	dif-v2/lcd-board.c
	lcd/lcd-controller.c
	lcd/r61505.c
	lcd/l5f30539p00.c
	lcd/jbt6k71.c
)
add_peripheral_test(sim sim/test.c)
add_peripheral_test(sim-clock sim/clock.c cgu/clock.c)
add_peripheral_test(sim-dma sim/test-dma.c)
add_peripheral_test(sim-card sim/test-card.c)
add_peripheral_test(sim-card-dma sim/test-card.c)
target_compile_definitions(sim-card-dma PRIVATE SIM_HARDWARE_T0=1)
add_peripheral_test(sim-card-dma-start sim/test-card.c)
target_compile_definitions(sim-card-dma-start PRIVATE SIM_DMA_START_TEST=1)
add_peripheral_test(sim-card-timers sim/test-card.c)
target_compile_definitions(sim-card-timers PRIVATE SIM_TIMER_TEST=1)
add_peripheral_test(sim-card-timing sim/test-card.c cgu/clock.c)
target_compile_definitions(sim-card-timing PRIVATE SIM_TIMING_TEST=1)
add_peripheral_test(sim-card-latency sim/test-card.c cgu/clock.c)
target_compile_definitions(sim-card-latency PRIVATE SIM_LATENCY_TEST=1)
add_peripheral_test(sim-card-rw sim/test-card.c)
target_compile_definitions(sim-card-rw PRIVATE SIM_RW_TEST=1)
add_peripheral_test(sim-card-info sim/test-card.c)
target_compile_definitions(sim-card-info PRIVATE SIM_DUMP_CARD_INFO=1)
add_peripheral_test(sim-no-card sim/test-card.c)
target_compile_definitions(sim-no-card PRIVATE SIM_NO_CARD=1)
add_peripheral_test(cfi cfi/test.c cfi/cfi.c)
add_peripheral_test(cfi-intel cfi-intel/test.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-rw cfi-intel/rw.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-timing cfi-intel/timing.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-simultaneous cfi-intel/simultaneous.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-suspend cfi-intel/suspend.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-code cfi-intel/code.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-regions cfi-intel/regions.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-st-regions cfi-intel/regions.c cfi-intel/intel.c cfi/cfi.c)
target_compile_definitions(cfi-st-regions PRIVATE TEST_M58PR512=1)
add_peripheral_test(cfi-intel-buffer-abort cfi-intel/buffer-abort.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-efa-rw cfi-intel/efa-rw.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-intel-otp-rw cfi-intel/otp-rw.c cfi-intel/intel.c cfi/cfi.c)
add_peripheral_test(cfi-amd cfi-amd/test.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-rw cfi-amd/rw.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-errors cfi-amd/errors.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-protection cfi-amd/protection.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-chip-erase cfi-amd/chip-erase.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-timing cfi-amd/timing.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-simultaneous cfi-amd/simultaneous.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-suspend cfi-amd/suspend.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-code cfi-amd/code.c cfi-amd/amd.c cfi/cfi.c)
add_peripheral_test(cfi-amd-command-address cfi-amd/command-address.c cfi-amd/amd.c cfi/cfi.c)
