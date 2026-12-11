#!/usr/bin/env python3
import argparse
import struct
import sys

FLASH_BASE = 0xA0000000
BOOTCORE_SIZE = 0x40000
BOOTCORE_MAGIC_OFFSET = 0x3C
BOOTCORE_INTERFACE_OFFSET = 0x1200
BOOTCORE_INTERFACE = bytes([0x00, 0x03, 0x4C, 0x53])
HOOK_OFFSET = 0x101C
HOOK_ORIGINAL = struct.pack("<I", 0xEB000003)
STUB_OFFSET = 0x1A000
STUB_END_OFFSET = 0x3A000


def encode_bl(source, target):
	return struct.pack("<I", 0xEB000000 | (((target - (source + 8)) >> 2) & 0xFFFFFF))


def main():
	parser = argparse.ArgumentParser(description="Install the emergency menu into an EL71/E71 bootcore")
	parser.add_argument("input", help="fullflash or a dump of its first 256 KiB")
	parser.add_argument("stub", help="emergency-stub.bin")
	parser.add_argument("output")
	args = parser.parse_args()

	image = bytearray(open(args.input, "rb").read())
	stub = open(args.stub, "rb").read()

	if len(image) < BOOTCORE_SIZE:
		sys.exit("image is smaller than the bootcore block")
	if image[BOOTCORE_MAGIC_OFFSET:BOOTCORE_MAGIC_OFFSET + 4] != b"CJKT":
		sys.exit("no CJKT bootcore header")
	if image[BOOTCORE_INTERFACE_OFFSET:BOOTCORE_INTERFACE_OFFSET + 4] != BOOTCORE_INTERFACE:
		sys.exit("bootcore interface is not version 3.0 (BC85)")
	if len(stub) > STUB_END_OFFSET - STUB_OFFSET:
		sys.exit(f"stub is too large: {len(stub)} bytes")

	hook = encode_bl(FLASH_BASE + HOOK_OFFSET, FLASH_BASE + STUB_OFFSET)
	current_hook = bytes(image[HOOK_OFFSET:HOOK_OFFSET + 4])
	if current_hook == hook:
		image[STUB_OFFSET:STUB_END_OFFSET] = b"\xFF" * (STUB_END_OFFSET - STUB_OFFSET)
	elif current_hook != HOOK_ORIGINAL:
		sys.exit(f"unexpected instruction at {FLASH_BASE + HOOK_OFFSET:08X}: {current_hook.hex()}")
	if any(byte != 0xFF for byte in image[STUB_OFFSET:STUB_END_OFFSET]):
		sys.exit(f"free bootcore area {FLASH_BASE + STUB_OFFSET:08X}-{FLASH_BASE + STUB_END_OFFSET:08X} is not erased")

	image[STUB_OFFSET:STUB_OFFSET + len(stub)] = stub
	image[HOOK_OFFSET:HOOK_OFFSET + 4] = hook
	open(args.output, "wb").write(image)
	print(f"emergency menu installed: {len(stub)} bytes at {FLASH_BASE + STUB_OFFSET:08X}")


main()
