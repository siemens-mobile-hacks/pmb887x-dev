#include <pmb887x.h>

#include "test.h"

struct register_case {
	const char *name;
	volatile uint32_t *reg;
};

static void test_register(const struct register_case *test_case) {
	volatile uint8_t *bytes = (volatile uint8_t *) test_case->reg;
	volatile uint16_t *halves = (volatile uint16_t *) test_case->reg;

	test_category(test_case->name);
	*test_case->reg = 0x015A;
	test_eq_u32("byte 0 read", 0x5A, bytes[0]);
	test_eq_u32("byte 1 read", 0x01, bytes[1]);
	test_eq_u32("lower halfword read", 0x015A, halves[0]);

	bytes[0] = 0x3C;
	test_eq_u32("byte 0 write keeps byte 1", 0x013C, *test_case->reg);
	bytes[1] = 0;
	test_eq_u32("byte 1 write keeps byte 0", 0x003C, *test_case->reg);
	halves[0] = 0x01A5;
	test_eq_u32("lower halfword write", 0x01A5, *test_case->reg);
	halves[1] = 0x00FF;
	test_eq_u32("upper halfword write keeps the lower halfword", 0x01A5, *test_case->reg);
}

int main(void) {
	const struct register_case CASES[] = {
		{ "USART FDV", &USART_FDV(USART1) },
		{ "SSC BR", &SSC_BR },
#ifdef PMB8875
		{ "DIF BR", &DIF_BR },
#endif
		{ "CAPCOM T0REL", &CAPCOM_T0REL(CAPCOM0) },
	};

	test_start("Byte and halfword register access test");
	USART_CLC(USART1) = 1 << MOD_CLC_RMC_SHIFT;
	SSC_CLC = 1 << MOD_CLC_RMC_SHIFT;
	SSC_CON = 0;
#ifdef PMB8875
	DIF_CLC = 1 << MOD_CLC_RMC_SHIFT;
	DIF_CON = 0;
#endif
	CAPCOM_CLC(CAPCOM0) = 1 << MOD_CLC_RMC_SHIFT;
	CAPCOM_T01CON(CAPCOM0) = 0;
	for (uint32_t i = 0; i < ARRAY_SIZE(CASES); i++)
		test_register(&CASES[i]);
	return test_finish();
}
