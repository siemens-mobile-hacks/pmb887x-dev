#include <string.h>

#include "../commands.h"
#include "../protocol.h"

typedef struct chip_info_t chip_info_t;

struct chip_info_t {
	uint32_t address;
	uint32_t size;
	uint8_t cs;
	uint8_t region_count;
	uint16_t command_set;
	uint16_t vid;
	uint16_t pid[3];
	uint32_t write_buffer_size;
	uint32_t efa_size;
	uint32_t efa_block_size;
	uint32_t otp_size;
};

_Static_assert(sizeof(chip_info_t) == 36, "chip info layout");

void command_flash_info(const frame_t *frame) {
	uint32_t chip_count = flash_get_window_count();
	uint32_t size = sizeof(chip_count);
	memcpy(protocol_chunk, &chip_count, sizeof(chip_count));
	for (uint32_t i = 0; i < chip_count; i++) {
		const flash_window_t *window = flash_get_window(i);
		const nor_die_t *die = window->die;
		chip_info_t info = {
			.address = window->address,
			.size = window->size,
			.cs = window->cs,
			.region_count = window->region_count,
			.command_set = die->command_set,
			.vid = die->vid,
			.pid = { die->pid[0], die->pid[1], die->pid[2] },
			.write_buffer_size = die->buffer_size,
			.efa_size = die->efa_size,
			.efa_block_size = die->efa_block_size,
			.otp_size = die->otp_size,
		};
		uint32_t regions_size = window->region_count * sizeof(nor_region_t);
		memcpy(protocol_chunk + size, &info, sizeof(info));
		memcpy(protocol_chunk + size + sizeof(info), window->regions, regions_size);
		size += sizeof(info) + regions_size;
	}
	frame_send(FRAME_OK, frame->seq, protocol_chunk, size);
}
