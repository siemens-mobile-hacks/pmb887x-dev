#!/bin/bash
cd $(dirname $0)
./gen_headers_qemu.pl --modules ../../qemu
./gen_headers_qemu.pl --peripherals ../../qemu
./gen_decoder.pl --modules ../../qemu ../../qemu/hw/ifx/dsp/peripheral/regs.c
./gen_decoder.pl --peripherals ../../qemu
./gen_qemu_flashes.pl > ../../qemu/hw/block/cfi-flash/parts.c
./gen_dsp_headers.pl --qemu ../../qemu/hw/ifx/dsp/peripheral/regs.h
./gen_soc_qemu.pl ../../qemu/hw/ifx/soc/pmb887x/chips.c ../../qemu/hw/ifx/dsp/configs.c
./gen_dsp_rom_qemu.pl ../../qemu/hw/ifx/dsp
