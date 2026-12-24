#include "flash.h"

#include "cfi-amd/amd.h"
#include "cfi-intel/intel.h"
#include "mmu.h"
#include "test.h"

#define FLASH_CS 0
#define FLASH_CACHED 0xC0000000
#define FLASH_WINDOW_MASK 1
#define FLASH_WINDOW_BYTES (64 << 20)

#define LINE_BYTES 32
#define LINE_WORDS 8
#define CHUNK_COUNT 64
#define JUMP_LINES 0x9E3779B1
#define SPEED_ACCESSES 16384
/* Keeps the measured code the same in every program: link-time optimization otherwise shifts the results. */
#define MEASURED_CODE __attribute__((noinline, noclone, aligned(LINE_BYTES)))

static const struct flash_chip KNOWN_CHIPS[] = {
	{ .manufacturer = 0x0089, .device = 0x880D, .family = FLASH_FAMILY_L18 },
	{ .manufacturer = 0x0020, .device = 0x8819, .family = FLASH_FAMILY_M18 },
	{ .manufacturer = 0x0089, .device = 0x887E, .family = FLASH_FAMILY_M18 },
	{ .manufacturer = 0x0089, .device = 0x88B0, .family = FLASH_FAMILY_M18 },
};

/* The asynchronous mode of the second chip in S75: a 16-bit read takes 200 ns, twice the access time. */
const struct flash_settings FLASH_SLOWEST_SETTINGS = {
	.buscon = (
		EBU_BUSCON_AGEN_ASYNC_DEMULTIPLEXED |
		EBU_BUSCON_PORTW_16BIT |
		EBU_BUSCON_BCGEN_CONTROL |
		EBU_BUSCON_DLOAD |
		EBU_BUSCON_CMULT_4 |
		EBU_BUSCON_CTYPE_MULTIPLEXED |
		EBU_BUSCON_AALIGN |
		(1 << EBU_BUSCON_MULTMAP_SHIFT)
	),
	.busap = (
		(1 << EBU_BUSAP_ADDRC_SHIFT) |
		(4 << EBU_BUSAP_CMDDELAY_SHIFT) |
		(3 << EBU_BUSAP_WAITRDC_SHIFT) |
		(2 << EBU_BUSAP_WAITWRC_SHIFT) |
		(1 << EBU_BUSAP_DATAC_SHIFT) |
		(2 << EBU_BUSAP_RDRECOVC_SHIFT) |
		(2 << EBU_BUSAP_WRRECOVC_SHIFT) |
		(1 << EBU_BUSAP_DTARDWR_SHIFT) |
		(1 << EBU_BUSAP_DTACS_SHIFT)
	),
	.rcr = 0xBFCF,
};

static uint32_t stream_reference[CHUNK_COUNT];
static uint32_t jumps_reference[CHUNK_COUNT];

static void caches_flush(void) {
	mmu_flush_dcache();
	__asm__ volatile("mcr p15, 0, %0, c7, c5, 0" : : "r" (0) : "memory");
}

void flash_map_init(void) {
	mmu_map_identity();
	mmu_map(FLASH_CACHED, FLASH_WINDOW_BASE, FLASH_WINDOW_BYTES, MMU_WRITE_THROUGH);
	mmu_enable();
}

/* The chip accepts asynchronous commands in both read modes, so the EBU leaves the burst mode first, enters it last. */
void flash_set_settings(const struct flash_settings *settings) {
	caches_flush();
	EBU_CON = settings->ebu_con;
	EBU_BUSCON(FLASH_CS) = FLASH_SLOWEST_SETTINGS.buscon;
	EBU_BUSAP(FLASH_CS) = FLASH_SLOWEST_SETTINGS.busap;

	cfi_program_configuration(FLASH_WINDOW_BASE, settings->rcr, false);
	cfi_enter_read_array(FLASH_WINDOW_BASE);

	EBU_BFCON = settings->bfcon;
	EBU_BUSAP(FLASH_CS) = settings->busap;
	EBU_BUSCON(FLASH_CS) = settings->buscon;
	(void) EBU_BUSCON(FLASH_CS);
}

static bool flash_has_intel_commands(struct cfi_geometry *geometry) {
	cfi_enter_query(FLASH_WINDOW_BASE);
	if (!cfi_has_query_signature(FLASH_WINDOW_BASE))
		return false;
	cfi_read_geometry(FLASH_WINDOW_BASE, geometry);
	return (
		geometry->command_set == P_ID_INTEL_EXT ||
		geometry->command_set == P_ID_INTEL_STD ||
		geometry->command_set == P_ID_INTEL_PERFORMANCE
	);
}

bool flash_detect(struct flash_chip *chip) {
	cfi_disable_chip_selects();
	cfi_map(FLASH_CS, FLASH_WINDOW_BASE, FLASH_WINDOW_MASK);
	flash_set_settings(&FLASH_SLOWEST_SETTINGS);
	struct cfi_geometry geometry;
	if (!flash_has_intel_commands(&geometry)) {
		MMIO16(FLASH_WINDOW_BASE) = AMD_CMD_RESET;
		return false;
	}

	cfi_enter_id(FLASH_WINDOW_BASE);
	uint32_t manufacturer = cfi_read_word(FLASH_WINDOW_BASE, 0);
	uint32_t device = cfi_read_word(FLASH_WINDOW_BASE, 1);
	cfi_enter_read_array(FLASH_WINDOW_BASE);
	for (size_t i = 0; i < ARRAY_SIZE(KNOWN_CHIPS); i++) {
		if (KNOWN_CHIPS[i].manufacturer == manufacturer && KNOWN_CHIPS[i].device == device) {
			*chip = KNOWN_CHIPS[i];
			chip->bytes = MIN(geometry.size, FLASH_WINDOW_BYTES);
			return true;
		}
	}
	return false;
}

static inline uint32_t hash_line(uint32_t hash, const uint32_t *line) {
	__asm__ volatile(
		"ldmia %1, {r2-r6, r8-r10}\n"
		"add %0, r2, %0, ror #1\n"
		"add %0, r3, %0, ror #1\n"
		"add %0, r4, %0, ror #1\n"
		"add %0, r5, %0, ror #1\n"
		"add %0, r6, %0, ror #1\n"
		"add %0, r8, %0, ror #1\n"
		"add %0, r9, %0, ror #1\n"
		"add %0, r10, %0, ror #1\n"
		: "+r" (hash) : "r" (line) : "r2", "r3", "r4", "r5", "r6", "r8", "r9", "r10", "memory");
	return hash;
}

static uint32_t hash_stream_chunk(const struct flash_chip *chip, uint32_t chunk) {
	size_t chunk_bytes = chip->bytes / CHUNK_COUNT;
	uint32_t address = FLASH_CACHED + chunk * chunk_bytes;
	uint32_t hash = 0;
	for (uint32_t end = address + chunk_bytes; address != end; address += LINE_BYTES)
		hash = hash_line(hash, (const uint32_t *) address);
	return hash;
}

static inline uint32_t jump_address(const struct flash_chip *chip, uint32_t index) {
	return FLASH_CACHED + ((index * JUMP_LINES) & (chip->bytes / LINE_BYTES - 1)) * LINE_BYTES;
}

/* Every line fill starts far from the previous one and at another word of the line. */
static uint32_t hash_jumps_chunk(const struct flash_chip *chip, uint32_t chunk) {
	uint32_t lines = chip->bytes / LINE_BYTES / CHUNK_COUNT;
	uint32_t hash = 0;
	for (uint32_t index = chunk * lines; index < (chunk + 1) * lines; index++) {
		const uint32_t *line = (const uint32_t *) jump_address(chip, index);
		hash += ((const volatile uint32_t *) line)[index % LINE_WORDS];
		hash = hash_line(hash, line);
	}
	return hash;
}

static void test_chunks(
	const struct flash_chip *chip,
	uint32_t (*hash_chunk)(const struct flash_chip *chip, uint32_t chunk),
	const uint32_t *reference,
	struct flash_errors *errors
) {
	caches_flush();
	for (uint32_t chunk = 0; chunk < CHUNK_COUNT; chunk++) {
		if (hash_chunk(chip, chunk) != reference[chunk]) {
			if (errors->count == 0)
				errors->address = chunk * (chip->bytes / CHUNK_COUNT);
			errors->count++;
		}
		test_watchdog_reset();
	}
}

void flash_test(const struct flash_chip *chip, struct flash_errors *errors) {
	test_chunks(chip, hash_jumps_chunk, jumps_reference, errors);
	test_chunks(chip, hash_stream_chunk, stream_reference, errors);
}

/* The second read shows whether the reference itself can be trusted. */
bool flash_read_reference(const struct flash_chip *chip) {
	flash_set_settings(&FLASH_SLOWEST_SETTINGS);
	for (uint32_t chunk = 0; chunk < CHUNK_COUNT; chunk++) {
		stream_reference[chunk] = hash_stream_chunk(chip, chunk);
		jumps_reference[chunk] = hash_jumps_chunk(chip, chunk);
		test_watchdog_reset();
	}
	struct flash_errors errors = { 0 };
	flash_test(chip, &errors);
	return errors.count == 0;
}

static MEASURED_CODE uint32_t load_line(uint32_t hash, const uint32_t *line) {
	return hash_line(hash, line);
}

/* Loads a line into the instruction cache, which is a code fetch for the bus. */
static MEASURED_CODE uint32_t prefetch_code_line(uint32_t hash, const uint32_t *line) {
	__asm__ volatile("mcr p15, 0, %0, c7, c13, 1" : : "r" (line) : "memory");
	return hash;
}

static MEASURED_CODE uint32_t load_word(uint32_t hash, const uint32_t *line) {
	return hash + *(const volatile uint32_t *) ((uint32_t) line - FLASH_CACHED + FLASH_WINDOW_BASE);
}

/* The stride of the accesses is in lines. With a zero stride they hit the cache and show the cost of the loop. */
static MEASURED_CODE uint32_t measure_accesses_ns(
	const struct flash_chip *chip,
	uint32_t (*access)(uint32_t hash, const uint32_t *line),
	uint32_t stride
) {
	uint32_t line_mask = chip->bytes / LINE_BYTES - 1;
	uint32_t hash = 0;
	caches_flush();
	stopwatch_t start = stopwatch_get();
	for (uint32_t index = 0; index < SPEED_ACCESSES; index++)
		hash = access(hash, (const uint32_t *) (FLASH_CACHED + ((index * stride) & line_mask) * LINE_BYTES));
	uint32_t elapsed_ns = stopwatch_elapsed_ns(start) / SPEED_ACCESSES;
	test_watchdog_reset();
	return elapsed_ns;
}

/* The word loop is as short as the code loop, and an uncached word has no cache hit to measure it with. */
void flash_measure_speed(const struct flash_chip *chip, struct flash_speed *speed) {
	uint32_t data_loop_ns = measure_accesses_ns(chip, load_line, 0);
	uint32_t code_loop_ns = measure_accesses_ns(chip, prefetch_code_line, 0);
	speed->next_line_ns = measure_accesses_ns(chip, load_line, 1) - data_loop_ns;
	speed->far_line_ns = measure_accesses_ns(chip, load_line, JUMP_LINES) - data_loop_ns;
	speed->far_word_ns = measure_accesses_ns(chip, load_word, JUMP_LINES) - code_loop_ns;
	speed->next_code_line_ns = measure_accesses_ns(chip, prefetch_code_line, 1) - code_loop_ns;
	speed->far_code_line_ns = measure_accesses_ns(chip, prefetch_code_line, JUMP_LINES) - code_loop_ns;
}
