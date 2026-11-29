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
	uint32_t chip_count = flash_get_chip_count();
	uint32_t size = sizeof(chip_count);
	memcpy(protocol_chunk, &chip_count, sizeof(chip_count));
	for (uint32_t i = 0; i < chip_count; i++) {
		const flash_chip_t *chip = flash_get_chip(i);
		chip_info_t info = {
			.address = chip->address,
			.size = chip->size,
			.cs = chip->cs,
			.region_count = chip->region_count,
			.command_set = chip->command_set,
			.vid = chip->vid,
			.pid = { chip->pid[0], chip->pid[1], chip->pid[2] },
			.write_buffer_size = chip->write_buffer_size,
			.efa_size = flash_get_space_size(chip, FLASH_SPACE_EFA),
			.efa_block_size = chip->efa_block_size,
			.otp_size = flash_get_space_size(chip, FLASH_SPACE_OTP),
		};
		uint32_t regions_size = chip->region_count * sizeof(flash_region_t);
		memcpy(protocol_chunk + size, &info, sizeof(info));
		memcpy(protocol_chunk + size + sizeof(info), chip->regions, regions_size);
		size += sizeof(info) + regions_size;
	}
	frame_send(FRAME_OK, frame->seq, protocol_chunk, size);
}
