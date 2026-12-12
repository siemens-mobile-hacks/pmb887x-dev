#include <assert.h>
#include <string.h>
#include <common/md5/md5.h>

#include "test.h"
#include "vkp.h"

#define FIXTURE_BASE 0xA0100000
#define FIXTURE_SIZE (63 * 1024 * 1024)

struct corpus {
	char magic[4];
	uint32_t count;
};

struct fixture {
	uint32_t name_size;
	uint32_t size;
	uint32_t valid;
	uint8_t digest[MD5_DIGEST_SIZE];
};

_Static_assert(sizeof(struct corpus) == 8, "VKP corpus header");
_Static_assert(sizeof(struct fixture) == 28, "VKP fixture header");

static vkp_patch_t patch;

static bool read_bytes(void *context, uint32_t offset, void *data, uint32_t size) {
	test_watchdog_serve();
	memcpy(data, (uint8_t *) context + offset, size);
	return true;
}

static void digest_writes(uint8_t *digest) {
	md5_t hash;
	md5_init(&hash);
	for (uint32_t i = 0; i < patch.count; i++) {
		const vkp_write_t *write = &patch.writes[i];
		uint8_t flags[] = { write->is_undoable, write->has_old };
		md5_update(&hash, &write->address, sizeof(write->address));
		md5_update(&hash, &write->size, sizeof(write->size));
		md5_update(&hash, flags, sizeof(flags));
		if (write->has_old)
			md5_update(&hash, patch.data + write->old_offset, write->size);
		md5_update(&hash, patch.data + write->new_offset, write->size);
	}
	md5_finish(&hash, digest);
}

void run_tests(void) {
	uint8_t *data = (uint8_t *) FIXTURE_BASE;
	struct corpus header;
	memcpy(&header, data, sizeof(header));
	assert(!memcmp(header.magic, "VKP1", 4) && header.count);
	uint32_t offset = sizeof(header);
	for (uint32_t i = 0; i < header.count; i++) {
		struct fixture fixture;
		assert(sizeof(fixture) <= FIXTURE_SIZE - offset);
		memcpy(&fixture, data + offset, sizeof(fixture));
		offset += sizeof(fixture);
		char name[512];
		assert(fixture.name_size < sizeof(name) && fixture.name_size <= FIXTURE_SIZE - offset);
		memcpy(name, data + offset, fixture.name_size);
		name[fixture.name_size] = 0;
		offset += fixture.name_size;
		assert(fixture.size <= FIXTURE_SIZE - offset);
		vkp_reader_t reader = { .read = read_bytes, .context = data + offset, .length = fixture.size };
		bool valid = vkp_parse(&reader, &patch);
		if (valid && fixture.valid) {
			uint8_t digest[MD5_DIGEST_SIZE];
			digest_writes(digest);
			test_eq_memory(name, fixture.digest, digest, sizeof(digest));
		} else {
			test_eq_u32(name, fixture.valid, valid);
		}
		offset += fixture.size;
	}
}
