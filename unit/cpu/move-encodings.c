#include <pmb887x.h>
#include <printf.h>

#include "cpu/move-unit.h"
#include "test.h"

#define SUM 28

static uint32_t memory[4] = { 0x03020100, 0x07060504, 0x0B0A0908, 0x0F0E0D0C };

static uint32_t execute(struct cpu_context *context, uint32_t instruction, uint32_t r0) {
	move_context_reset(context);
	context->r[0] = r0;
	cpu_execute(context, instruction);
	return context->r[0];
}

/* The MOVE ignores opc1, CRm, bit 3 of CRn and bits 2:1 of opc2; bit 0 of opc2 selects the block buffer. */
static void test_register_transfers(void) {
	struct cpu_context context;
	bool registers_match = true;
	bool buffer_matches = true;

	test_category("MCR and MRC fields");
	move_reset();
	for (uint32_t word = 0; word < 16; word++)
		move_buffer_write(word, 0x100 + word);
	for (uint32_t fields = 0; fields < 8 * 4 * 16; fields++) {
		uint32_t opc1 = fields >> 6;
		uint32_t opc2 = ((fields >> 4) & 3) << 1;
		uint32_t crm = fields & 15;
		uint32_t bits = opc1 << 21 | opc2 << 5 | crm;

		execute(&context, UMCR(MOVE_ACCUMULATOR) | bits, fields + 1);
		registers_match &= context.exit == CPU_EXIT_SWI;
		registers_match &= execute(&context, UMRC(MOVE_ACCUMULATOR + 8) | bits, 0) == fields + 1;
		buffer_matches &= execute(&context, UMRBB(fields & 15) | bits, 0) == 0x100 + (fields & 15);
		buffer_matches &= context.exit == CPU_EXIT_SWI;
	}
	test_check("Even opc2 reaches the registers", registers_match);
	test_check("Odd opc2 reaches the block buffer", buffer_matches);
	test_eq_u32("MRC2 reads CR_ID", 0x41001020, execute(&context, UMRC(MOVE_ID) | 0xF0000000, 0));
}

/* Bit 0 of CRd selects UBBLD or USALD; bits 3:1 and the N bit have no effect. */
static void test_loads(void) {
	struct cpu_context context;

	test_category("LDC fields");
	for (uint32_t fields = 0; fields < 32; fields++) {
		uint32_t crd = fields & 15;
		uint32_t instruction = (UBBLD_R0 & ~(0xF000U | BIT(22))) | (fields >> 4) << 22 | crd << 12;

		printf("# N=%u CRd=%u\n", (unsigned int) (fields >> 4), (unsigned int) crd);
		move_reset();
		execute(&context, instruction, (uint32_t) memory);
		test_eq_u32("Load completes", CPU_EXIT_SWI, context.exit);
		test_eq_u32("Block buffer", crd & 1 ? 0 : 0x07060504, move_buffer_read(1));
		test_eq_u32("CR_ACC", crd & 1 ? SUM : 0, move_register_read(MOVE_ACCUMULATOR));
	}
	move_reset();
	execute(&context, UBBLD_R0 | 0xF0000000, (uint32_t) memory);
	test_eq_u32("LDC2 loads the block buffer", 0x07060504, move_buffer_read(1));
}

static void test_undefined(void) {
	struct cpu_context context;

	test_category("Undefined instructions");
	for (uint32_t fields = 0; fields < 16; fields++) {
		execute(&context, 0xEE000800 | fields << 20 | fields << 12, 0);
		test_eq_u32("CDP", CPU_EXIT_UNDEFINED, context.exit);
		execute(&context, 0xED800800 | (fields & 1) << 22 | fields << 12, (uint32_t) memory);
		test_eq_u32("STC", CPU_EXIT_UNDEFINED, context.exit);
	}
	execute(&context, 0xEC410800, 0);
	test_eq_u32("MCRR", CPU_EXIT_UNDEFINED, context.exit);
	test_eq_u32("LR points past the instruction", cpu_execute_address(), context.r[15]);

	for (uint32_t coprocessor = 0; coprocessor < 14; coprocessor++) {
		if (coprocessor == 8)
			continue;
		printf("# CP%u\n", (unsigned int) coprocessor);
		execute(&context, 0xEE100010 | coprocessor << 8, 0);
		test_eq_u32("MRC from an absent coprocessor", CPU_EXIT_UNDEFINED, context.exit);
		execute(&context, 0xED900000 | coprocessor << 8, (uint32_t) memory);
		test_eq_u32("LDC to an absent coprocessor", CPU_EXIT_UNDEFINED, context.exit);
	}
}

int main(void) {
	test_start("MOVE coprocessor encodings");
	test_register_transfers();
	test_loads();
	test_undefined();
	return test_finish();
}
