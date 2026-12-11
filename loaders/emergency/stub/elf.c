#include "elf.h"

#include <pmb887x.h>
#include <string.h>

#define ELF_MAX_PROGRAM_HEADERS	16
#define ELF_REL_TYPE_MASK		0xFF
#define ELF_WORD_ALIGN_MASK		3

enum elf_ident_index {
	ELF_IDENT_CLASS = 4,
	ELF_IDENT_DATA = 5,
};

enum elf_class {
	ELF_CLASS_32 = 1,
};

enum elf_data {
	ELF_DATA_LITTLE_ENDIAN = 1,
};

enum elf_type {
	ELF_TYPE_EXEC = 2,
	ELF_TYPE_DYN = 3,
};

enum elf_machine {
	ELF_MACHINE_ARM = 40,
};

enum elf_segment_type {
	ELF_SEGMENT_LOAD = 1,
	ELF_SEGMENT_DYNAMIC = 2,
};

enum elf_dynamic_tag {
	ELF_DYNAMIC_NULL = 0,
	ELF_DYNAMIC_RELA = 7,
	ELF_DYNAMIC_REL = 17,
	ELF_DYNAMIC_RELSZ = 18,
	ELF_DYNAMIC_RELENT = 19,
};

enum elf_relocation_type {
	ELF_RELOCATION_ARM_NONE = 0,
	ELF_RELOCATION_ARM_RELATIVE = 23,
};

struct elf_header {
	uint8_t ident[16];
	uint16_t type;
	uint16_t machine;
	uint32_t version;
	uint32_t entry;
	uint32_t program_header_offset;
	uint32_t section_header_offset;
	uint32_t flags;
	uint16_t header_size;
	uint16_t program_header_size;
	uint16_t program_header_count;
	uint16_t section_header_size;
	uint16_t section_header_count;
	uint16_t section_names_index;
};

struct elf_program_header {
	uint32_t type;
	uint32_t offset;
	uint32_t virtual_address;
	uint32_t physical_address;
	uint32_t file_size;
	uint32_t memory_size;
	uint32_t flags;
	uint32_t align;
};

struct elf_dynamic {
	int32_t tag;
	uint32_t value;
};

struct elf_relocation {
	uint32_t offset;
	uint32_t info;
};

_Static_assert(sizeof(struct elf_header) == 52, "ELF32 header size");
_Static_assert(sizeof(struct elf_program_header) == 32, "ELF32 program header size");

static const uint8_t ELF_MAGIC[4] = { 0x7F, 'E', 'L', 'F' };

static bool elf_is_supported(const struct elf_header *header) {
	return memcmp(header->ident, ELF_MAGIC, sizeof(ELF_MAGIC)) == 0 &&
		header->ident[ELF_IDENT_CLASS] == ELF_CLASS_32 &&
		header->ident[ELF_IDENT_DATA] == ELF_DATA_LITTLE_ENDIAN &&
		header->machine == ELF_MACHINE_ARM &&
		(header->type == ELF_TYPE_EXEC || header->type == ELF_TYPE_DYN) &&
		header->program_header_size == sizeof(struct elf_program_header) &&
		header->program_header_count <= ELF_MAX_PROGRAM_HEADERS;
}

struct elf_image {
	uint32_t bias;
	uint32_t start;
	uint32_t end;
};

struct elf_relocation_table {
	uint32_t address;
	uint32_t size;
	uint32_t entry_size;
};

static bool elf_get_load_span(
	const struct elf_program_header *segments,
	uint32_t count,
	uint32_t *start,
	uint32_t *end
) {
	*start = UINT32_MAX;
	*end = 0;
	for (uint32_t i = 0; i < count; i++) {
		const struct elf_program_header *segment = &segments[i];
		if (segment->type != ELF_SEGMENT_LOAD)
			continue;
		if (segment->file_size > segment->memory_size || segment->virtual_address > UINT32_MAX - segment->memory_size)
			return false;
		*start = MIN(*start, segment->virtual_address);
		*end = MAX(*end, segment->virtual_address + segment->memory_size);
	}
	return *start < *end;
}

static bool elf_image_contains(const struct elf_image *image, uint32_t address, uint32_t size) {
	return address >= image->start && address <= image->end && size <= image->end - address;
}

static bool elf_is_relocation_table_valid(
	const struct elf_image *image,
	const struct elf_relocation_table *table
) {
	return table->entry_size == sizeof(struct elf_relocation) &&
		(table->address & ELF_WORD_ALIGN_MASK) == 0 &&
		elf_image_contains(image, table->address, table->size);
}

static bool elf_read_relocation_table(
	const struct elf_program_header *dynamic_segment,
	const struct elf_image *image,
	struct elf_relocation_table *table
) {
	uint32_t dynamic_address = dynamic_segment->virtual_address + image->bias;
	bool is_aligned = (dynamic_address & ELF_WORD_ALIGN_MASK) == 0;
	if (!is_aligned || !elf_image_contains(image, dynamic_address, dynamic_segment->memory_size))
		return false;

	*table = (struct elf_relocation_table) { .entry_size = sizeof(struct elf_relocation) };
	const struct elf_dynamic *dynamic = (const struct elf_dynamic *) dynamic_address;
	for (uint32_t i = 0; i < dynamic_segment->memory_size / sizeof(*dynamic); i++) {
		switch (dynamic[i].tag) {
			case ELF_DYNAMIC_NULL:
				return table->size == 0 || elf_is_relocation_table_valid(image, table);
			case ELF_DYNAMIC_RELA:
				return false;
			case ELF_DYNAMIC_REL:
				table->address = dynamic[i].value + image->bias;
				break;
			case ELF_DYNAMIC_RELSZ:
				table->size = dynamic[i].value;
				break;
			case ELF_DYNAMIC_RELENT:
				table->entry_size = dynamic[i].value;
				break;
		}
	}
	return false;
}

static bool elf_relocate(const struct elf_program_header *segments, uint32_t count, const struct elf_image *image) {
	const struct elf_program_header *dynamic_segment = NULL;
	for (uint32_t i = 0; i < count; i++) {
		if (segments[i].type == ELF_SEGMENT_DYNAMIC)
			dynamic_segment = &segments[i];
	}
	if (!dynamic_segment)
		return true;

	struct elf_relocation_table table;
	if (!elf_read_relocation_table(dynamic_segment, image, &table))
		return false;

	for (uint32_t offset = 0; offset < table.size; offset += table.entry_size) {
		const struct elf_relocation *relocation = (const struct elf_relocation *) (table.address + offset);
		switch (relocation->info & ELF_REL_TYPE_MASK) {
			case ELF_RELOCATION_ARM_NONE:
				break;
			case ELF_RELOCATION_ARM_RELATIVE: {
				uint32_t target = relocation->offset + image->bias;
				uint32_t value;
				if (!elf_image_contains(image, target, sizeof(value)))
					return false;
				memcpy(&value, (const void *) target, sizeof(value));
				value += image->bias;
				memcpy((void *) target, &value, sizeof(value));
				break;
			}
			default:
				return false;
		}
	}
	return true;
}

bool elf_load(fat_file_t *file, uint32_t base, uint32_t limit, uint32_t *entry) {
	struct elf_header header;
	if (!fat_read(file, 0, &header, sizeof(header)) || !elf_is_supported(&header))
		return false;

	struct elf_program_header segments[ELF_MAX_PROGRAM_HEADERS];
	uint32_t count = header.program_header_count;
	if (!fat_read(file, header.program_header_offset, segments, count * sizeof(segments[0])))
		return false;

	uint32_t start;
	uint32_t end;
	if (!elf_get_load_span(segments, count, &start, &end))
		return false;
	uint32_t bias = header.type == ELF_TYPE_DYN ? base - start : 0;
	struct elf_image image = { .bias = bias, .start = start + bias, .end = end + bias };
	if (image.start < base || image.end > limit || image.end < image.start)
		return false;

	for (uint32_t i = 0; i < count; i++) {
		const struct elf_program_header *segment = &segments[i];
		if (segment->type != ELF_SEGMENT_LOAD)
			continue;
		uint8_t *destination = (uint8_t *) (segment->virtual_address + bias);
		if (!fat_read(file, segment->offset, destination, segment->file_size))
			return false;
		for (uint32_t offset = segment->file_size; offset < segment->memory_size; offset += 0x10000) {
			memset(destination + offset, 0, MIN(segment->memory_size - offset, 0x10000));
			wdt_serve();
		}
	}

	if (header.type == ELF_TYPE_DYN && !elf_relocate(segments, count, &image))
		return false;
	if (!elf_image_contains(&image, header.entry + bias, sizeof(uint32_t)))
		return false;
	*entry = header.entry + bias;
	return true;
}
