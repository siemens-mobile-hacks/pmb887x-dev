#include <pmb887x.h>
#include <gen/dsp.h>

#include "dsp/dsp-hw.h"
#include "test.h"

/* Word offset of the test area: past the Mask ROM boot buffer, which DREAD of a few words uses from offset 2. */
#define AREA 0x100
#define AREA_WORDS 4

static volatile uint8_t *const SHARED_RAM8 = (volatile uint8_t *) DSP_RAM_BASE;
static volatile uint32_t *const SHARED_RAM32 = (volatile uint32_t *) DSP_RAM_BASE;

static const uint16_t PATTERN[AREA_WORDS] = { 0x1357, 0x9BDF, 0x2468, 0xACE0 };
static const uint16_t BYTE_STORE_RESULT[AREA_WORDS] = { 0x12AB, 0xCD78, 0, 0 };

static void clear_area(void) {
	for (size_t i = 0; i < AREA_WORDS; i++)
		dsp_hw_shared_memory[AREA + i] = 0;
}

static bool dsp_read_area(uint16_t *words) {
	return dsp_hw_read_data(TEAK_SHARED_RAM_BASE + AREA, words, AREA_WORDS);
}

static void print_words(const char *who, const uint16_t *words) {
	printf("# %s: %04X %04X %04X %04X\n", who, (unsigned int) words[0], (unsigned int) words[1],
		(unsigned int) words[2], (unsigned int) words[3]);
}

static void check_dsp_view(const char *name, const uint16_t *expected) {
	uint16_t words[AREA_WORDS];

	if (!test_check("DREAD returns the test area", dsp_read_area(words)))
		return;
	print_words("DSP view", words);
	test_eq_memory(name, expected, words, sizeof(words));
}

static void validate_halfword_access(void) {
	test_category("16-bit access");
	clear_area();
	if (test_fault_guard()) {
		test_fault_guard_end();
		test_check("16-bit stores and loads complete", false);
		return;
	}
	for (size_t i = 0; i < AREA_WORDS; i++)
		dsp_hw_shared_memory[AREA + i] = PATTERN[i];
	uint16_t words[AREA_WORDS];
	for (size_t i = 0; i < AREA_WORDS; i++)
		words[i] = dsp_hw_shared_memory[AREA + i];
	test_fault_guard_end();

	print_words("ARM 16-bit loads", words);
	test_eq_memory("16-bit loads return the 16-bit stores", PATTERN, words, sizeof(words));
	check_dsp_view("the DSP reads the 16-bit stores", PATTERN);
}

static void validate_word_access(void) {
	test_category("32-bit access");
	clear_area();
	if (test_fault_guard()) {
		test_fault_guard_end();
		test_check("32-bit stores and loads complete", false);
		return;
	}
	SHARED_RAM32[AREA / 2] = 0x9BDF1357;
	SHARED_RAM32[AREA / 2 + 1] = 0xACE02468;
	uint16_t words[AREA_WORDS];
	for (size_t i = 0; i < AREA_WORDS; i++)
		words[i] = dsp_hw_shared_memory[AREA + i];
	uint32_t loaded = SHARED_RAM32[AREA / 2];
	test_fault_guard_end();

	print_words("ARM 16-bit loads after 32-bit stores", words);
	test_eq_memory("a 32-bit store writes the low half to the lower word", PATTERN, words, sizeof(words));
	check_dsp_view("the DSP reads the 32-bit stores as two words", PATTERN);
	test_eq_u32("a 32-bit load returns the lower word in the low half", 0x9BDF1357, loaded);
}

static void validate_byte_access(void) {
	test_category("8-bit access");
	clear_area();
	if (test_fault_guard()) {
		test_fault_guard_end();
		test_check("8-bit stores and loads complete", false);
		return;
	}
	dsp_hw_shared_memory[AREA] = 0x1234;
	dsp_hw_shared_memory[AREA + 1] = 0x5678;
	SHARED_RAM8[AREA * 2] = 0xAB;
	SHARED_RAM8[AREA * 2 + 3] = 0xCD;
	uint16_t low_replaced = dsp_hw_shared_memory[AREA];
	uint16_t high_replaced = dsp_hw_shared_memory[AREA + 1];
	uint8_t low_byte = SHARED_RAM8[AREA * 2 + 2];
	uint8_t high_byte = SHARED_RAM8[AREA * 2 + 1];
	test_fault_guard_end();

	printf("# ARM 16-bit loads after 8-bit stores: %04X %04X, 8-bit loads: %02X %02X\n",
		(unsigned int) low_replaced, (unsigned int) high_replaced, (unsigned int) low_byte, (unsigned int) high_byte);
	test_eq_u32("an 8-bit store to an even address replaces only the low byte", 0x12AB, low_replaced);
	test_eq_u32("an 8-bit store to an odd address replaces only the high byte", 0xCD78, high_replaced);
	test_eq_u32("an 8-bit load from an even address returns the low byte", 0x78, low_byte);
	test_eq_u32("an 8-bit load from an odd address returns the high byte", 0x12, high_byte);
	check_dsp_view("the DSP reads the 8-bit stores", BYTE_STORE_RESULT);
}

int main(void) {
	test_start("ARM DSP Shared RAM access width test");
	DSP_CLC = 1 << MOD_CLC_RMC_SHIFT;

	if (!test_check("Mask ROM boot dispatcher becomes ready", dsp_hw_reset()))
		return test_finish();

	validate_halfword_access();
	validate_word_access();
	validate_byte_access();
	return test_finish();
}
