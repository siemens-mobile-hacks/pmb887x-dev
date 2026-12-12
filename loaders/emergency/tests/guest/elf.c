#include <assert.h>
#include <pmb887x.h>
#include <string.h>

#include "test.h"
#include "elf.h"
#include "sd.h"
#include "storage.h"
#include "workspace.h"

union recovery_workspace workspace;

struct elf_fixture {
	uint8_t ident[16];
	uint16_t type;
	uint16_t machine;
	uint32_t version;
	uint32_t entry;
	uint32_t segments_offset;
	uint32_t sections_offset;
	uint32_t flags;
	uint16_t header_size;
	uint16_t segment_size;
	uint16_t segment_count;
	uint16_t section_info[3];
	struct segment {
		uint32_t type;
		uint32_t offset;
		uint32_t address;
		uint32_t physical;
		uint32_t file_size;
		uint32_t memory_size;
		uint32_t flags;
		uint32_t alignment;
	} segments[2];
	uint32_t pointer;
	uint32_t dynamic[6];
	uint32_t relocation_offset;
	uint32_t relocation_type;
};

static struct elf_fixture image = {
	.ident = { 0x7F, 'E', 'L', 'F', 1, 1, 1 },
	.type = 3, .machine = 40, .version = 1, .entry = 4,
	.segments_offset = 52, .header_size = 52, .segment_size = 32, .segment_count = 2,
	.segments = {
		{ .type = 1, .offset = 116, .file_size = 36, .memory_size = 64 },
		{ .type = 2, .address = 4, .memory_size = 24 },
	},
	.pointer = 12,
	.dynamic = { 17, 28, 18, 8, 0, 0 },
	.relocation_type = 23,
};

_Static_assert(sizeof(image) == 152, "ELF32 fixture size");
static uint32_t memory[16];

static void save_image(const char *name, uint32_t size) {
	storage_file_t file;
	assert(storage_create("boot", name, &file));
	assert(storage_write(&file, &image, size));
	assert(storage_close(&file));
}

static bool load_image(const char *path, uint32_t limit, uint32_t *entry) {
	fat_file_t file;
	assert(fat_open(path, &file));
	return elf_load(&file, (uint32_t) memory, limit, entry);
}

void run_tests(void) {
	assert(test_is_qemu());
	assert(sd_init() == SD_STATUS_OK && storage_mount());
	char label[STORAGE_NAME_MAX];
	assert(f_getlabel("", label, NULL) == FR_OK && !strcmp(label, "RECOVERY"));
	uint32_t base = (uint32_t) memory;
	uint32_t limit = base + sizeof(memory);
	struct segment *load = &image.segments[0];
	save_image("dyn.elf", sizeof(image));
	save_image("short.elf", sizeof(image) - 1);
	load->file_size = load->memory_size + 1;
	save_image("large.elf", sizeof(image));
	load->file_size = 36;
	image.relocation_offset = sizeof(memory) - 1;
	save_image("end.elf", sizeof(image));
	image.relocation_offset = 0;
	image.relocation_type = 2;
	save_image("abs.elf", sizeof(image));
	image.type = 2;
	image.entry = base;
	load->address = base;
	image.segment_count = 1;
	save_image("exec.elf", sizeof(image));
	image.entry = limit;
	save_image("bad.elf", sizeof(image));

	assert(fat_mount());
	uint32_t entry;
	memset(memory, 0xAB, sizeof(memory));
	assert(load_image("boot/dyn.elf", limit, &entry));
	test_check("ET_DYN relative relocation and zero fill",
		entry == base + 4 && memory[0] == base + 12 && !memory[ARRAY_SIZE(memory) - 1]);
	test_check("segment crosses RAM boundary", !load_image("boot/dyn.elf", limit - 1, &entry));
	test_check("truncated payload", !load_image("boot/short.elf", limit, &entry));
	test_check("file larger than memory segment", !load_image("boot/large.elf", limit, &entry));
	test_check("relocation crosses segment end", !load_image("boot/end.elf", limit, &entry));
	test_check("unsupported R_ARM_ABS32", !load_image("boot/abs.elf", limit, &entry));
	test_check("ET_EXEC absolute entry", load_image("boot/exec.elf", limit, &entry) && entry == base && memory[0] == 12);
	test_check("entry outside segment", !load_image("boot/bad.elf", limit, &entry));
}
