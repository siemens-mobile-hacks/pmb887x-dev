#include <string.h>

#include "device.h"
#include "test.h"

#define IN_SLOT 2
#define OUT_SLOT 3

static const struct fifo_case {
	uint32_t start;
	uint32_t size_code;
	size_t offset;
} CASES[] = {
	{ 0x20, 1, 0 },
	{ 0x21, 1, 32 },
	{ 0x21, 2, 0 },
	{ 0x22, 2, 64 },
	{ 0x23, 2, 64 },
	{ 0x24, 2, 128 },
	{ 0x30, 2, 512 },
};

static uint8_t expected[511];
static uint8_t received[511];

static bool test_overlap(const struct fifo_case *c) {
	if (!usb_test_configure(2, 0x20, 5))
		return false;
	if (!usb_test_configure(1, c->start, c->size_code))
		return false;
	bool filled = usb_test_transfer(USB_TEST_OUT, 2, sizeof(received));
	if (!test_check("OUT completes before IN overwrites shared RAM", filled))
		return false;

	if (!test_eq_u32("OUT FIFO occupancy before overlap", sizeof(received), USB_EP_COUNT(1) & GENMASK(10, 0)))
		return false;
	for (size_t i = 0; i < 8; i++)
		USB_EP_DATA(IN_SLOT) = 0xA5;
	for (size_t i = 0; i < sizeof(received); i++)
		received[i] = USB_EP_DATA(OUT_SLOT);

	usb_test_fill(2, expected, sizeof(expected));
	if (c->offset < sizeof(expected))
		memset(expected + c->offset, 0xA5, 8);
	printf("# IN FIFO %lu bytes at start %02lX, offset %u bytes from OUT FIFO\n",
		16UL << c->size_code, c->start, c->offset);
	test_eq_memory("FIFO start uses 32-byte units and aligns down to FIFO size", expected, received, sizeof(received));
	return true;
}

int main(void) {
	if (!usb_test_connect())
		return 1;
	test_start("USB FIFO addressing");
	for (size_t i = 0; i < ARRAY_SIZE(CASES); i++) {
		if (!test_overlap(&CASES[i]))
			break;
	}
	return test_finish();
}
