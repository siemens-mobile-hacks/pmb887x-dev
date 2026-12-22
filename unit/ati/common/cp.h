#pragma once

#include <pmb887x.h>
#include <stdbool.h>
#include <stdint.h>

#define CP_RING_BASE 0x0011C000U
#define CP_RING_DWORDS 4096U
#define CP_ME_RAM_WORDS 256U
#define CP_RB_BUFSZ 0xBU
#define CP_RING_WRAP_BLOCK_SIZE 2U
#define PM4_TYPE0_ONE_REG_WR BIT(15)
#define PM4_TYPE1 0x40000000U
#define PM4_TYPE2 0x80000000U
#define PM4_TYPE3 0xC0000000U

enum pm4_opcode {
	PM4_NOP = 0x10,
	PM4_PAINT = 0x11,
	PM4_BITBLT = 0x12,
	PM4_SMALLTEXT = 0x13,
	PM4_HOSTDATA_BLT = 0x14,
	PM4_POLYLINE = 0x15,
	PM4_MONO_BITBLT_MULTI = 0x16,
	PM4_POLYSCANLINES = 0x18,
	PM4_NEXT_CHAR = 0x19,
	PM4_PAINT_MULTI = 0x1A,
	PM4_BITBLT_MULTI = 0x1B,
	PM4_TRANS_BITBLT = 0x1C,
	PM4_PLY_NEXTSCAN = 0x1D,
	PM4_SET_SCISSORS = 0x1E,
	PM4_POLYLINE_SEGMENT = 0x1F,
	PM4_WAIT_FOR_INTERRUPT = 0x28,
};

struct cp_insn {
	uint32_t lo;
	uint32_t hi;
};

struct cp_me_state {
	uint16_t base;
	uint16_t index;
	uint32_t acc;
	uint16_t scr;
	uint16_t pc;
};

bool cp_microcode_is_present(void);
void cp_load_microcode(void);
void cp_me_write(uint32_t address, struct cp_insn insn);
void cp_me_install_dispatch(uint32_t routine);
struct cp_insn cp_me_read(uint32_t address);
uint32_t cp_statmux_read(uint32_t mux);
struct cp_me_state cp_me_state_read(void);
void cp_ring_init(void);
void cp_ring_put(uint32_t value);
bool cp_ring_commit(uint32_t timeout_us);
void cp_restart(void);
uint32_t cp_type0(uint32_t offset, uint32_t count);
uint32_t cp_type3(uint32_t opcode, uint32_t count);
