#include <pmb887x.h>

#include "ati/common/ati.h"
#include "ati/common/cp.h"
#include "test.h"

#define ROUTINE 0x20U
#define RAM_OPERAND 0xF0U
#define RAM_TARGET 0x98U
#define SCRATCH_COUNT 3U
#define SCRATCH_FILL 0xEEEE0000U
#define ME_TIMEOUT_US 20000U
#define ME_TAIL_MAX 8U
#define READ_VALUE 0xABCD1234U
#define PM4_GUI_MASTER_CNTL BIT(7)
#define BRUSH_TYPES 16U

struct me_operands {
	uint32_t index;
	uint32_t base_scr;
	uint32_t acc;
	uint32_t pm4;
	uint32_t ram;
};

struct me_result {
	bool hung;
	uint16_t base;
	uint16_t index;
	uint16_t scr;
	uint32_t acc;
};

struct me_output_result {
	struct me_result state;
	uint32_t scratch[SCRATCH_COUNT];
	uint32_t ram_hi;
	uint32_t ram_lo;
};

static const struct me_operands OPERANDS[] = {
	{ 0x0123, 0x00000155, 0x12345678, 0x9ABCDEF0, 0x13579BDF },
	{ 0x0000, 0x0000FFFF, 0x00010000, 0x00000001, 0x00000000 },
	{ 0x3FFF, 0x00008000, 0x80008000, 0x7F7F8080, 0x80000001 },
	{ 0x0001, 0x0000ABCD, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF },
	{ 0x2AAA, 0x00000AAA, 0x0F1E2D3C, 0x4B5A6978, 0x0C0FFEE0 },
};

#define OPERAND_SETS ARRAY_SIZE(OPERANDS)
#define OUTPUT_SETS 2U

#include "cp-me-golden.inc"

static const struct cp_insn PROLOGUE[] = {
	{ 0x00A05000, 2 }, /* iREQ; oRDY; index = pm4[13:0]; cont */
	{ 0x00065000, 2 }, /* iREQ; oRDY; acc = pm4; cont */
	{ 0x01200000, 2 }, /* base = acc[11:0]; cont */
	{ 0x00098000, 2 }, /* scr = accl; cont */
	{ 0x00065000, 2 }, /* iREQ; oRDY; acc = pm4; cont */
};

static const struct cp_insn NOP_REPEAT = { 0x00005000, 0 }; /* iREQ; oRDY; repeat */

static void me_restart(void) {
	cp_restart();
	cp_me_install_dispatch(ROUTINE);
}

static void scratch_fill(void) {
	for (uint32_t i = 0; i < SCRATCH_COUNT; i++)
		ati_mm_write(W218X_SCRATCH_REG0 + i * 4, SCRATCH_FILL | i);
}

static bool me_submit(uint32_t opcode, const uint32_t *body, uint32_t length) {
	cp_ring_put(cp_type3(opcode, length));
	for (uint32_t i = 0; i < length; i++)
		cp_ring_put(body[i]);
	if (cp_ring_commit(ME_TIMEOUT_US))
		return true;
	me_restart();
	return false;
}

static bool me_run(const struct cp_insn *program, uint32_t count, const uint32_t *body, uint32_t length) {
	for (uint32_t i = 0; i < count; i++)
		cp_me_write(ROUTINE + i, program[i]);
	return me_submit(PM4_NOP, body, length);
}

static struct me_result me_result_read(bool completed) {
	if (!completed)
		return (struct me_result) { .hung = true };
	struct cp_me_state state = cp_me_state_read();
	return (struct me_result) { false, state.base, state.index, state.scr, state.acc };
}

static struct me_result me_run_with_operands(
	const struct cp_insn *tail,
	uint32_t tail_count,
	const struct me_operands *operands
) {
	struct cp_insn program[ARRAY_SIZE(PROLOGUE) + ME_TAIL_MAX];
	for (uint32_t i = 0; i < ARRAY_SIZE(PROLOGUE); i++)
		program[i] = PROLOGUE[i];
	for (uint32_t i = 0; i < tail_count; i++)
		program[ARRAY_SIZE(PROLOGUE) + i] = tail[i];
	cp_me_write(RAM_OPERAND, (struct cp_insn) { operands->ram, 0 });
	uint32_t body[] = { operands->index, operands->base_scr, operands->acc, operands->pm4, PM4_TYPE2, PM4_TYPE2 };
	bool completed = me_run(program, ARRAY_SIZE(PROLOGUE) + tail_count, body, ARRAY_SIZE(body));
	return me_result_read(completed);
}

static bool me_result_equal(const struct me_result *a, const struct me_result *b) {
	return a->hung == b->hung && a->base == b->base && a->index == b->index && a->scr == b->scr && a->acc == b->acc;
}

static void me_result_print(const char *table, uint32_t set, uint32_t code, const struct me_result *r) {
	printf("# GOLDEN %s %lu %02lX { %d, 0x%04X, 0x%04X, 0x%04X, 0x%08lX },\n", table, set, code, r->hung, r->base,
		r->index, r->scr, r->acc);
}

static void test_me_ram(void) {
	test_category("ME RAM");
	ati_mm_write(W218X_CP_ME_RAM_ADDR, 0);
	for (uint32_t i = 0; i < CP_ME_RAM_WORDS; i++) {
		ati_mm_write(W218X_CP_ME_RAM_DATAH, 0x100 | i);
		ati_mm_write(W218X_CP_ME_RAM_DATAL, i * 0x01010101U ^ 0xA5C3F00FU);
	}
	test_eq_u32("ME_RAM_ADDR wraps after 256 DATAL writes", 0, ati_mm_read(W218X_CP_ME_RAM_ADDR));
	uint32_t errors = 0;
	ati_mm_write(W218X_CP_ME_RAM_RADDR, 0);
	for (uint32_t i = 0; i < CP_ME_RAM_WORDS; i++) {
		uint32_t hi = ati_mm_read(W218X_CP_ME_RAM_DATAH);
		uint32_t lo = ati_mm_read(W218X_CP_ME_RAM_DATAL);
		if (hi != (i & W218X_CP_ME_RAM_DATAH_ME_RAM_DATAH) || lo != (i * 0x01010101U ^ 0xA5C3F00FU))
			errors++;
	}
	test_eq_u32("DATAH keeps 6 bits; a DATAL read advances RADDR", 0, errors);
	ati_mm_write(W218X_CP_ME_RAM_RADDR, 7);
	uint32_t lo = ati_mm_read(W218X_CP_ME_RAM_DATAL);
	test_eq_u32("RADDR selects the word read through DATAL", 7 * 0x01010101U ^ 0xA5C3F00FU, lo);
	test_eq_u32("DATAH after a DATAL read shows the next word", 8, ati_mm_read(W218X_CP_ME_RAM_DATAH));
	ati_mm_write(W218X_CP_ME_RAM_ADDR, 0x10);
	ati_mm_write(W218X_CP_ME_RAM_DATAH, 0x2A);
	ati_mm_write(W218X_CP_ME_RAM_DATAL, 0x11111111);
	ati_mm_write(W218X_CP_ME_RAM_DATAL, 0x22222222);
	test_eq_u32("each DATAL write advances ME_RAM_ADDR", 0x12, ati_mm_read(W218X_CP_ME_RAM_ADDR));
	struct cp_insn second = cp_me_read(0x11);
	test_eq_u32("DATAH is latched for following DATAL writes (low)", 0x22222222, second.lo);
	test_eq_u32("DATAH is latched for following DATAL writes (high)", 0x2A, second.hi);
	ati_soft_reset();
	struct cp_insn kept = cp_me_read(0x11);
	test_eq_u32("ME RAM survives the soft reset (low)", 0x22222222, kept.lo);
	test_eq_u32("ME RAM survives the soft reset (high)", 0x2A, kept.hi);
}

static void test_input_fifo(void) {
	test_category("Packet input");
	static const uint32_t BODY[] = { 0x12345678, 0x9ABCDEF0, 0x0F0F0F0F, 0x55AA55AA };
	static const struct cp_insn NO_POP[] = {
		{ 0x00003098, 2 }, /* iREQ; oREQ; oaddr = ram; odata = pm4; address = SCRATCH_REG0; cont */
		{ 0x00003099, 2 }, /* iREQ; oREQ; odata = pm4; address = SCRATCH_REG1; cont */
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	scratch_fill();
	test_check("packet completes", me_run(NO_POP, ARRAY_SIZE(NO_POP), BODY, ARRAY_SIZE(BODY)));
	test_eq_u32("iREQ loads the first body dword", 0x12345678, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("iREQ without oRDY reloads the same dword", 0x12345678, ati_mm_read(W218X_SCRATCH_REG1));

	static const struct cp_insn POP[] = {
		{ 0x00007098, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG0; cont */
		{ 0x00007099, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG1; cont */
		{ 0x0000309A, 2 }, /* iREQ; oREQ; odata = pm4; address = SCRATCH_REG2; cont */
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	scratch_fill();
	test_check("packet completes", me_run(POP, ARRAY_SIZE(POP), BODY, ARRAY_SIZE(BODY)));
	test_eq_u32("first iREQ; oRDY output", 0x12345678, ati_mm_read(W218X_SCRATCH_REG0));
	test_eq_u32("oRDY pops the dword", 0x9ABCDEF0, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("third dword after two pops", 0x0F0F0F0F, ati_mm_read(W218X_SCRATCH_REG2));

	static const struct cp_insn OVERRUN[] = {
		{ 0x00007098, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG0; cont */
		{ 0x00007099, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG1; cont */
		{ 0x0000709A, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG2; cont */
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	scratch_fill();
	test_check("packet completes", me_run(OVERRUN, ARRAY_SIZE(OVERRUN), BODY, 2));
	test_eq_u32("second dword is output", 0x9ABCDEF0, ati_mm_read(W218X_SCRATCH_REG1));
	test_eq_u32("iREQ past the packet end ends the handler", SCRATCH_FILL | 2, ati_mm_read(W218X_SCRATCH_REG2));
}

static void test_call_stack(void) {
	test_category("Call and return");
	static const struct cp_insn PROGRAM[] = {
		{ 0x00000028, 0x18 }, /* 20: call 28 */
		{ 0x01000000, 2 },    /* 21: base++; cont */
		{ 0x00005000, 0 },    /* 22: iREQ; oRDY; repeat */
		{ 0x00000000, 0 },
		{ 0x00000000, 0 },
		{ 0x00000000, 0 },
		{ 0x00000000, 0 },
		{ 0x00000000, 0 },
		{ 0x0000002C, 0x18 }, /* 28: call 2C */
		{ 0x00400000, 2 },    /* 29: index++; cont */
		{ 0x00000000, 6 },    /* 2A: retmark */
		{ 0x00000000, 0 },
		{ 0x00400000, 2 },    /* 2C: index++; cont */
		{ 0x00000000, 6 },    /* 2D: retmark */
	};
	static const uint32_t BODY[] = { PM4_TYPE2, PM4_TYPE2 };
	test_check("nested calls complete", me_run(PROGRAM, ARRAY_SIZE(PROGRAM), BODY, ARRAY_SIZE(BODY)));
	struct cp_me_state state = cp_me_state_read();
	test_eq_u32("both callees ran once", 2, state.index);
	test_eq_u32("the outer return reached the caller", 1, state.base);
}

static void test_packet_start(void) {
	test_category("Packet start");
	static const struct cp_insn PROGRAM[] = {
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	static const uint32_t BODY[] = { PM4_TYPE2 };
	cp_me_write(ROUTINE, PROGRAM[0]);
	cp_ring_put(0xC0001055);
	cp_ring_put(BODY[0]);
	test_check("packet with header bits 7:0 completes", cp_ring_commit(ME_TIMEOUT_US));
	test_eq_u32("base is loaded from header bits 11:0", 0x055, cp_me_state_read().base);
	cp_ring_put(0xC0001BAA);
	cp_ring_put(BODY[0]);
	test_check("opcode 0x1B packet completes", cp_ring_commit(ME_TIMEOUT_US));
	test_eq_u32("opcode bits 11:8 are part of base", 0xBAA, cp_me_state_read().base);
}

struct me_read_case {
	const char *name;
	uint32_t mask;
	struct cp_insn insn;
	uint32_t acc;
};

static void test_register_read(void) {
	test_category("Register read");
	static const struct me_read_case CASES[] = {
		{ "the read leaves acc unchanged", 0xFFFF0000, { 0x00000000, 2 }, 0xFFFF0000 },
		{ "ALU 2A: acc = acc & data", 0xFFFF0000, { 0x00150000, 2 }, 0xABCD0000 },
		{ "ALU 2B: acc = acc | data", 0xFFFF0000, { 0x00158000, 2 }, 0xFFFF1234 },
		{ "ALU 2C: acc = acc ^ data", 0xFFFF0000, { 0x00160000, 2 }, 0x54321234 },
		{ "ALU 2D: acc = data", 0xFFFF0000, { 0x00168000, 2 }, 0xABCD1234 },
		{ "jtest jumps when acc & data is not 0", 0x00000200, { ROUTINE + 5, 0x22 }, 0x00000200 },
		{ "jtest continues when acc & data is 0", 0x00000001, { ROUTINE + 5, 0x22 }, 0x00000000 },
	};
	ati_mm_write(W218X_SCRATCH_REG5, READ_VALUE);
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct cp_insn program[] = {
			{ 0x00065000, 2 },                                 /* 20: iREQ; oRDY; acc = pm4; cont */
			{ 0x00001000, 2 },                                 /* 21: iREQ; cont */
			{ 0x0017A000 | (W218X_SCRATCH_REG5 >> 2), 2 },     /* 22: oREQ; data = mm[address]; cont */
			CASES[i].insn,                                     /* 23 */
			{ CASES[i].insn.hi == 0x22 ? 0x00150000 : 0, 2 },  /* 24: acc = acc & data; cont, only after a jump */
			{ 0x00005000, 0 },                                 /* 25: iREQ; oRDY; repeat */
		};
		const uint32_t body[] = { CASES[i].mask, 0x55555555 };
		struct me_result result = me_result_read(me_run(program, ARRAY_SIZE(program), body, ARRAY_SIZE(body)));
		test_check("packet completes", !result.hung);
		test_eq_u32(CASES[i].name, CASES[i].acc, result.acc);
	}
	test_eq_u32("oREQ of a read does not write the register", READ_VALUE, ati_mm_read(W218X_SCRATCH_REG5));
}

static void test_gui_master_cntl(void) {
	test_category("Opcode bit 7");
	static const struct cp_insn PROGRAM[] = {
		{ 0x00007098, 2 }, /* iREQ; oREQ; oRDY; odata = pm4; address = SCRATCH_REG0; cont */
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	static const uint32_t BODY[] = { W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_NONE, 0x12345678 };
	ati_mm_write(W218X_DP_GUI_MASTER_CNTL, 0);
	scratch_fill();
	for (uint32_t i = 0; i < ARRAY_SIZE(PROGRAM); i++)
		cp_me_write(ROUTINE + i, PROGRAM[i]);
	test_check("packet completes", me_submit(PM4_NOP | PM4_GUI_MASTER_CNTL, BODY, ARRAY_SIZE(BODY)));
	test_eq_u32("the routine at 3 writes the first dword to DP_GUI_MASTER_CNTL",
		W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_NONE, ati_mm_read(W218X_DP_GUI_MASTER_CNTL));
	test_eq_u32("its return runs the opcode routine", 0x12345678, ati_mm_read(W218X_SCRATCH_REG0));
}

struct me_brush {
	uint16_t base;
	uint16_t index;
};

static void test_brush_load(void) {
	test_category("Brush load");
	static const struct me_brush BRUSHES[BRUSH_TYPES] = {
		{ 0x81E, 0x04 }, { 0x81F, 0x03 }, { 0x81E, 0x03 }, { 0x81F, 0x02 },
		{ 0x81E, 0x03 }, { 0x81F, 0x02 }, { 0x81E, 0x03 }, { 0x81F, 0x02 },
		{ 0x81E, 0x22 }, { 0x81F, 0x21 }, { 0x504, 0x08 }, { 0x504, 0x08 },
		{ 0x504, 0x08 }, { 0x81F, 0x01 }, { 0x81F, 0x01 }, { 0x504, 0x00 },
	};
	static const struct cp_insn PROGRAM[] = {
		{ 0x00065000, 2 }, /* iREQ; oRDY; acc = pm4; cont */
		{ 0x01400000, 2 }, /* base, index = brush registers of acc[7:4]; cont */
		{ 0x00005000, 0 }, /* iREQ; oRDY; repeat */
	};
	uint32_t mismatches = 0;
	for (uint32_t type = 0; type < BRUSH_TYPES; type++) {
		const uint32_t body[] = { type << W218X_DP_GUI_MASTER_CNTL_GMC_BRUSH_DATATYPE_SHIFT, PM4_TYPE2 };
		struct me_result result = me_result_read(me_run(PROGRAM, ARRAY_SIZE(PROGRAM), body, ARRAY_SIZE(body)));
		if (result.hung || result.base != BRUSHES[type].base || result.index != BRUSHES[type].index) {
			printf("# brush %lX: { 0x%03X, 0x%02X }\n", type, result.base, result.index);
			mismatches++;
		}
	}
	test_eq_u32("base and count for every brush type match the hardware golden", 0, mismatches);
}

struct me_index_case {
	const char *name;
	uint32_t acc;
	uint32_t code;
	uint16_t base;
	uint16_t index;
};

static void test_index_high_codes(void) {
	test_category("Index and base field, bit 25 set");
	static const struct me_index_case CASES[] = {
		{ "10: index = address[7:0]", 0x12348DEF, 0x10, 0xDEF, 0x056 },
		{ "11: index--, base++", 0x12348DEF, 0x11, 0xDF0, 0x122 },
		{ "12: base = index = 0", 0x12348DEF, 0x12, 0x000, 0x000 },
		{ "13: base = accl sign", 0x12348DEF, 0x13, 0x001, 0x123 },
		{ "13: base = acch sign << 1", 0x80010ABC, 0x13, 0x002, 0x123 },
		{ "14: no effect", 0x12348DEF, 0x14, 0xDEF, 0x123 },
	};
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		const struct cp_insn program[] = {
			{ 0x00A05000, 2 },                          /* iREQ; oRDY; index = pm4[13:0]; cont */
			{ 0x00065000, 2 },                          /* iREQ; oRDY; acc = pm4; cont */
			{ 0x01200000, 2 },                          /* base = acc[11:0]; cont */
			{ (CASES[i].code << 21) | 0x456, 2 },
			{ 0x00005000, 0 },                          /* iREQ; oRDY; repeat */
		};
		const uint32_t body[] = { 0x0123, CASES[i].acc, PM4_TYPE2 };
		struct me_result result = me_result_read(me_run(program, ARRAY_SIZE(program), body, ARRAY_SIZE(body)));
		test_eq_u32(CASES[i].name, (CASES[i].base << 16) | CASES[i].index, (result.base << 16) | result.index);
	}
}

static void test_same_instruction(void) {
	test_category("Fields of one instruction use the registers from before it");
	static const struct cp_insn PROGRAM[] = {
		{ 0x00065000, 2 },               /* 20: iREQ; oRDY; acc = pm4; cont */
		{ 0x01265000, 2 },               /* 21: iREQ; oRDY; acc = pm4; base = acc[11:0]; cont */
		{ 0x00098000, 2 },               /* 22: scr = accl; cont */
		{ 0x00065000, 2 },               /* 23: iREQ; oRDY; acc = pm4; cont */
		{ 0x00298000, 2 },               /* 24: scr = accl; index = scr; cont */
		{ 0x00065000, 2 },               /* 25: iREQ; oRDY; acc = pm4; cont */
		{ 0x00065000 | (ROUTINE + 8), 0x1A }, /* 26: iREQ; oRDY; acc = pm4; jaccz 28 */
		{ 0x01000000, 2 },               /* 27: base++; cont */
		{ 0x00005000, 0 },               /* 28: iREQ; oRDY; repeat */
	};
	static const uint32_t BODY[] = { 0x111, 0x222, 0x333, 0, 0x444, PM4_TYPE2 };
	struct me_result result = me_result_read(me_run(PROGRAM, ARRAY_SIZE(PROGRAM), BODY, ARRAY_SIZE(BODY)));
	test_check("packet completes", !result.hung);
	test_eq_u32("base = acc takes the old acc, jaccz tests the old acc", 0x111, result.base);
	test_eq_u32("index = scr takes the old scr", 0x222, result.index);
	test_eq_u32("scr = accl", 0x333, result.scr);
	test_eq_u32("acc = pm4", 0x444, result.acc);
}

static void test_dispatch(void) {
	test_category("Type-3 dispatch");
	for (uint32_t k = 0; k < 0x30; k++) {
		uint32_t routine = 0x40 + k * 2;
		cp_me_write(routine, (struct cp_insn) { 0x01E00000 | (0x100 + k), 2 }); /* base = 0x100 + k; cont */
		cp_me_write(routine + 1, NOP_REPEAT);
	}
	for (uint32_t word = 0; word < 0x0C; word++) {
		uint32_t bytes = 0;
		for (uint32_t b = 0; b < 4; b++)
			bytes |= (0x40 + (word * 4 + b) * 2) << (b * 8);
		cp_me_write(4 + word, (struct cp_insn) { bytes, 0 });
	}
	static const uint32_t BODY[] = { PM4_TYPE2 };
	uint32_t mismatches = 0;
	for (uint32_t opcode = 0; opcode < 0x100; opcode++) {
		cp_me_write(RAM_OPERAND, (struct cp_insn) { 0, 0 });
		me_submit(PM4_NOP, BODY, 1);
		bool completed = me_submit(opcode, BODY, 1);
		struct me_result r = me_result_read(completed);
		uint16_t expected = DISPATCH_GOLDEN[opcode];
		uint16_t actual = r.hung ? 0xFFFF : r.base;
		if (actual != expected) {
			printf("# GOLDEN dispatch 0 %02lX 0x%04X,\n", opcode, actual);
			mismatches++;
		}
		test_watchdog_serve();
	}
	test_eq_u32("opcode to routine mapping matches the hardware golden", 0, mismatches);
	cp_me_install_dispatch(ROUTINE);
}

static void sweep_field(
	const char *title,
	const char *table,
	uint32_t count,
	uint32_t shift,
	const struct me_result *golden
) {
	test_category(title);
	uint32_t mismatches = 0;
	for (uint32_t set = 0; set < OPERAND_SETS; set++) {
		for (uint32_t code = 0; code < count; code++) {
			struct cp_insn tail[] = { { 0x00001000 | (code << shift) | RAM_OPERAND, 2 }, NOP_REPEAT };
			struct me_result actual = me_run_with_operands(tail, ARRAY_SIZE(tail), &OPERANDS[set]);
			if (!me_result_equal(&actual, &golden[set * count + code])) {
				me_result_print(table, set, code, &actual);
				mismatches++;
			}
			test_watchdog_serve();
		}
	}
	test_eq_u32("every code matches the hardware golden", 0, mismatches);
}

static void sweep_flow(void) {
	test_category("Flow field");
	static const struct cp_insn MARKERS[] = {
		{ 0x01000000, 2 }, /* 26: base++; cont */
		{ 0x00005000, 0 }, /* 27: iREQ; oRDY; repeat */
		{ 0x00400000, 2 }, /* 28: index++; cont */
		{ 0x00400000, 2 }, /* 29: index++; cont */
		{ 0x00005000, 0 }, /* 2A: iREQ; oRDY; repeat */
	};
	uint32_t mismatches = 0;
	for (uint32_t set = 0; set < OPERAND_SETS; set++) {
		for (uint32_t code = 0; code < 64; code++) {
			struct cp_insn tail[1 + ARRAY_SIZE(MARKERS)] = { { ROUTINE + 8, code } };
			for (uint32_t i = 0; i < ARRAY_SIZE(MARKERS); i++)
				tail[1 + i] = MARKERS[i];
			struct me_result actual = me_run_with_operands(tail, ARRAY_SIZE(tail), &OPERANDS[set]);
			if (!me_result_equal(&actual, &FLOW_GOLDEN[set * 64 + code])) {
				me_result_print("flow", set, code, &actual);
				mismatches++;
			}
			test_watchdog_serve();
		}
	}
	test_eq_u32("every code matches the hardware golden", 0, mismatches);
}

static void sweep_output(void) {
	test_category("Output fields [31:25]");
	uint32_t mismatches = 0;
	for (uint32_t set = 0; set < OUTPUT_SETS; set++) {
		for (uint32_t code = 0; code < 128; code++) {
			scratch_fill();
			cp_me_write(RAM_TARGET, (struct cp_insn) { 0x5A5A5A5A, 0 });
			struct me_operands operands = OPERANDS[set];
			operands.base_scr = W218X_SCRATCH_REG1 >> 2;
			struct cp_insn tail[] = { { 0x00003000 | (code << 25) | (W218X_SCRATCH_REG0 >> 2), 2 }, NOP_REPEAT };
			struct me_output_result actual = { .state = me_run_with_operands(tail, ARRAY_SIZE(tail), &operands) };
			for (uint32_t i = 0; i < SCRATCH_COUNT; i++)
				actual.scratch[i] = ati_mm_read(W218X_SCRATCH_REG0 + i * 4);
			struct cp_insn ram = cp_me_read(RAM_TARGET);
			actual.ram_hi = ram.hi;
			actual.ram_lo = ram.lo;
			const struct me_output_result *expected = &OUTPUT_GOLDEN[set * 128 + code];
			bool equal = me_result_equal(&actual.state, &expected->state) &&
				actual.scratch[0] == expected->scratch[0] &&
				actual.scratch[1] == expected->scratch[1] &&
				actual.scratch[2] == expected->scratch[2] &&
				actual.ram_hi == expected->ram_hi &&
				actual.ram_lo == expected->ram_lo;
			if (!equal) {
				const struct me_result *r = &actual.state;
				printf("# GOLDEN output %lu %02lX { { %d, 0x%04X, 0x%04X, 0x%04X, 0x%08lX }, "
					"{ 0x%08lX, 0x%08lX, 0x%08lX }, 0x%02lX, 0x%08lX },\n", set, code, r->hung, r->base, r->index,
					r->scr, r->acc, actual.scratch[0], actual.scratch[1], actual.scratch[2], actual.ram_hi,
					actual.ram_lo);
				mismatches++;
			}
			test_watchdog_serve();
		}
	}
	test_eq_u32("every code matches the hardware golden", 0, mismatches);
}

int main(void) {
	test_start("ATI CP microengine");
	if (!test_check("ATI answers after power-up", ati_power_on()))
		return test_finish();
	test_me_ram();
	if (!cp_microcode_is_present()) {
		test_skip("CP microcode tests", "the board firmware has no CP microcode at the known address");
		return test_finish();
	}
	cp_load_microcode();
	cp_ring_init();
	cp_me_install_dispatch(ROUTINE);
	test_input_fifo();
	test_call_stack();
	test_packet_start();
	test_dispatch();
	test_same_instruction();
	test_register_read();
	test_gui_master_cntl();
	test_brush_load();
	test_index_high_codes();
	sweep_field("ALU field [20:15]", "alu", 64, 15, ALU_GOLDEN);
	sweep_field("Index and base field [24:21]", "index", 16, 21, INDEX_GOLDEN);
	sweep_flow();
	sweep_output();
	test_check("no read timed out", ati_read_timeouts == 0);
	return test_finish();
}
