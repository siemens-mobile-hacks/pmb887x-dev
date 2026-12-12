import assert from "node:assert/strict";

export const BLOCK = 0x40000;

export function regions(flash: Buffer) {
	const entries = new Map<string, Buffer>();
	entries.set("BCORE", flash.subarray(0, BLOCK));
	for (let end = 2 * BLOCK; end <= flash.length; end += BLOCK) {
		if (flash.readUIntBE(end - 22, 3) != 0xF0)
			continue;
		const name = flash.toString("utf8", end - 32, end - 24).split("\0")[0]!;
		const start = end - BLOCK;
		if (start >= 2 * BLOCK && !entries.has("FIRMWARE"))
			entries.set("FIRMWARE", flash.subarray(2 * BLOCK, start));
		const previous = entries.get(name);
		if (previous)
			assert.equal(previous.byteOffset + previous.length, flash.byteOffset + start);
		entries.set(name, flash.subarray(start - (previous?.length ?? 0), end));
	}
	const parts = [...entries].filter(([name]) => name.startsWith("FFS_")).map(([, data]) => data);
	assert.equal(parts.length, 3);
	const start = parts[0]!.byteOffset - flash.byteOffset;
	entries.set("FFS", flash.subarray(start, start + parts.reduce((size, data) => size + data.length, 0)));
	return entries;
}
