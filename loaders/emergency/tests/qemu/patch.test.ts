import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { ROOT, type Recovery } from "./Recovery.ts";
import { image, scenario } from "./fixture.ts";

const patches = join(ROOT, "../../../..");
const start = 0x500000;

scenario("vkp", () => ({}), async phone => {
	const vkp = readFileSync(join(patches, "patches-src/emergency_menu/build/emergency_menu.vkp"), "utf8");
	const expected = readFileSync(image);
	for (const line of vkp.split(/\r?\n/)) {
		const record = line.split(";")[0]!.trim();
		if (!record || record.startsWith("#"))
			continue;
		const [address, ...bytes] = record.split(/:\s*|\s+/);
		const offset = Number.parseInt(address!, 16);
		const data = Buffer.from(bytes.pop()!, "hex");
		const old = bytes.length ? Buffer.from(bytes[0]!, "hex") : Buffer.alloc(data.length, 255);
		assert(expected.subarray(offset, offset + old.length).equals(old), address!);
		data.copy(expected, offset);
	}
	assert(readFileSync(phone.flash).equals(expected), "VKP differs from installed bootcore");
	assert((await phone.memory(0xa000101c, 4)).equals(expected.subarray(0x101c, 0x1020)));
}, true);

scenario("vkp-conflict", () => ({
	card: { files: { "10773.vkp": join(patches, "patches/patches/EL71v45/10773-BS_SM_Black_EL71sw45_fixed2.vkp") } },
}), async phone => {
	const screen = await openPatch(phone, "10773.vkp");
	assert(screen.contains("4743") && screen.contains("cannot be applied") && screen.contains("A05C233A, line 23."));
	assert(!screen.softkey("Apply") && !screen.softkey("Revert"));
});

scenario("vkp-progress", () => {
	const original = readFileSync(image);
	const lines = [];
	for (let block = 0; block < 16; block++) {
		for (const offset of [0, 8]) {
			const address = 0x1000000 + block * 0x80000 + offset;
			const old = original[address]!;
			lines.push(hex(address, 8) + ": " + hex(old) + " " + hex(old ^ 255));
		}
	}
	return { card: { files: { "sparse.vkp": Buffer.from(lines.join("\n")) } } };
}, async phone => {
	await openPatch(phone, "sparse.vkp");
	await confirm(phone);
	await phone.waitScreen("Apply patch", "/4.0 MB");
	await phone.shot("progress");
	await phone.waitScreen("Apply patch", "MD5 verified.", 120);
});

scenario("vkp-apply-revert", () => ({
	card: { files: { "patches/test.vkp": makePatch(readFileSync(image)).text } },
}), async phone => {
	const original = readFileSync(phone.flash);
	const { writes } = makePatch(original);
	await phone.select("Apply patch (VKP)");
	await phone.waitTitle("/");
	await phone.select("patches/");
	await phone.waitTitle("/patches");
	await phone.press("Back");
	await phone.waitTitle("/");
	await phone.press("Back");
	const summary = await openPatch(phone, "patches/test.vkp");
	assert(summary.contains("can be applied") && summary.softkey("Apply") && summary.contains("8, 48 bytes"));
	await confirm(phone);
	await phone.waitScreen("Apply patch", "MD5 verified.", 120);
	const applied = Buffer.from(original);
	for (const [offset, bytes] of writes)
		bytes.copy(applied, offset);
	for (const [offset, bytes] of writes) {
		const actual = await phone.memory(0xa0000000 + offset, bytes.length);
		assert(actual.equals(applied.subarray(offset, offset + bytes.length)), hex(offset));
	}
	await phone.press("Mark");
	const screen = await openPatch(phone, "patches/test.vkp");
	assert(screen.contains("is applied") && screen.softkey("Revert"));
	await confirm(phone);
	await phone.waitScreen("Revert patch", "MD5 verified.", 120);
	await phone.stop();
	original.writeUInt16BE(0xdead, start + 0x300);
	assert(readFileSync(phone.flash).equals(original), "Revert must preserve only the non-undoable write");
});

async function openPatch(phone: Recovery, name: string) {
	await phone.waitTitle("Emergency Recovery");
	await phone.select("Apply patch (VKP)");
	await phone.waitTitle("/");
	if (name.startsWith("patches/")) {
		await phone.select("patches/");
		await phone.waitTitle("/patches");
	}
	await phone.select(name.split("/").pop()!);
	return phone.waitText("The patch", 60);
}

async function confirm(phone: Recovery) {
	await phone.press("Start");
	await phone.waitText("Do not remove the battery");
	await phone.press("Start");
}

function hex(value: number, digits = 2) {
	return value.toString(16).padStart(digits, "0");
}

function makePatch(original: Buffer) {
	let erased = 0x600000;
	const blank = Buffer.alloc(16, 255);
	while (erased < 0x2000000 && !original.subarray(erased, erased + blank.length).equals(blank))
		erased += 0x1000;
	assert(erased < 0x2000000);
	const writes = new Map<number, Buffer>();
	const lines: string[] = [];
	function record(offset: number, data: string, value = data, base = 0, old?: string) {
		const bytes = Buffer.from(data, "hex");
		const before = old ?? original.toString("hex", offset, offset + bytes.length);
		lines.push(hex(offset - base, 8) + ": " + before + " " + value);
		writes.set(offset, bytes);
	}
	record(start, "11223344");
	record(start + 0x10, "a0a1a2a3a4a5a6a7");
	record(start + 0x14, "55667788", "55667788", 0, "a4a5a6a7");
	record(0x51fffc, "c0c1c2c3c4c5c6c7");
	record(start + 0x100, "5445535453545231", '"TESTSTR1"');
	lines.push("+00500000");
	record(start + 0x200, "785634122c01", "0x12345678,0i00300", start);
	lines.push("+0", "#pragma disable undo");
	record(start + 0x300, "dead");
	lines.push("#pragma enable undo", "#pragma enable old_equal_ff", hex(erased, 8) + ": 0102030405060708",
		"#pragma disable old_equal_ff", "");
	writes.set(erased, Buffer.from("0102030405060708", "hex"));
	return { text: Buffer.from(lines.join("\r\n")), writes };
}
