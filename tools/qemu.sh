#!/bin/bash
cd $(dirname $0)
expand -t 4 ../lib/bt-hci.h > ../../qemu/include/hw/bluetooth/bt-hci.h
./gen_headers_qemu.pl > ../../qemu/hw/arm/pmb887x/gen/cpu_regs.h
./gen_headers_qemu.pl --peripherals ../../qemu/hw/arm/pmb887x/gen/peripheral ../../qemu
./gen_decoder.pl --peripherals ../../qemu
./gen_decoder.pl --header > ../../qemu/hw/arm/pmb887x/gen/cpu_meta.h
./gen_decoder.pl > ../../qemu/hw/arm/pmb887x/gen/cpu_meta.c
./gen_qemu_flashes.pl > ../../qemu/hw/block/cfi-flash/parts.c
./gen_dsp_headers.pl --qemu ../../qemu/hw/arm/pmb887x/gen
./gen_cpu_modules_qemu.pl > ../../qemu/hw/arm/pmb887x/gen/cpu_modules.c
./gen_dsp_rom_qemu.pl ../../qemu/hw/arm/pmb887x/gen
