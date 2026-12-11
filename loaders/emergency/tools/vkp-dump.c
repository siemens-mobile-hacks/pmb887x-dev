#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vkp.h"

static vkp_patch_t patch;
static char text[16 * 1024 * 1024];

static bool read_text(__attribute__((unused)) void *_context, uint32_t offset, void *buffer, uint32_t size) {
	memcpy(buffer, text + offset, size);
	return true;
}

static void print_hex(const uint8_t *data, uint32_t size) {
	for (uint32_t i = 0; i < size; i++)
		printf("%02x", data[i]);
}

int main(int argc, char **argv) {
	if (argc != 2)
		return 2;
	FILE *file = fopen(argv[1], "rb");
	if (!file)
		return 2;
	size_t length = fread(text, 1, sizeof(text), file);
	fclose(file);

	vkp_reader_t reader = { .read = read_text, .context = NULL, .length = length };
	if (!vkp_parse(&reader, &patch)) {
		printf("error %u\n", patch.error_line);
		return 0;
	}
	for (uint32_t i = 0; i < patch.count; i++) {
		const vkp_write_t *write = &patch.writes[i];
		printf("%08x %d ", write->address, write->is_undoable);
		if (write->has_old) {
			print_hex(&patch.data[write->old_offset], write->size);
		} else {
			printf("-");
		}
		printf(" ");
		print_hex(&patch.data[write->new_offset], write->size);
		printf("\n");
	}
	return 0;
}
