import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { join } from "node:path";
import { setTimeout as delay } from "node:timers/promises";
import { DUMPS, type Recovery } from "./Recovery.ts";
import { image, model, scenario } from "./fixture.ts";
import { BLOCK } from "./regions.ts";
import type { Card } from "./card.ts";
import { verifyBackups } from "./backup.ts";

const marker = Buffer.from("EMERGENCY-TEST!!");
const first = 0xc0010;
const file = "EL71_test_image.bin";
const fat32 = { sizeMiB: 512, format: 32 } satisfies Card;
const preserve = "All except bootcore";

const formats: (16 | 32)[] = [16, 32];
for (const format of formats) {
	scenario("list-fat" + format, () => ({
		card: { sizeMiB: format == 16 ? 256 : 512, format,
			files: { [file]: modified(), "el71.bin": image, "notes.txt": Buffer.alloc(4096) } },
	}), async phone => {
		const screen = await browser(phone);
		assert(screen.contains(file) && screen.contains("el71.bin"));
		assert(!screen.contains("notes.txt"));
	});
}

scenario("sdhc", () => ({ card: { ...fat32, sizeMiB: 4096, files: { "el71.bin": image } } }), async phone => {
	await browser(phone);
	await phone.select("el71.bin");
	await phone.waitScreen("el71.bin", "358941005120442", 60);
});

scenario("e71-warning", () => ({ card: { ...fat32, files: { [file]: join(DUMPS, "EL71.bin") } } }), async phone => {
	await browser(phone);
	await phone.select(file);
	const screen = await phone.waitTitle(file, 60);
	assert(screen.contains("WARNING: other phone model!") && screen.contains("WARNING: other phone's IMEI!"));
	await phone.press("Back");
	await phone.waitTitle("Emergency Recovery");
}, model == "E71");

for (const [name, choice, cancel] of [
	["keep-bootcore", preserve, false], ["everything", "Everything", false],
	["cancel-apply", preserve, true], ["cancel-everything", "Everything", true],
	["cancel-restore-verification", preserve, false], ["one-region", "FFS_1", false],
] as [string, string, boolean][]) {
	const filename = name == "everything" ? "el71.bin" : file;
	scenario(name, () => ({
		card: { ...(name == "everything" ? { sizeMiB: 256, format: 16 } : fat32), files: { [filename]: modified() } },
	}), async phone => {
		const expected = readFileSync(phone.flash);
		const check = await choose(phone, filename, choice);
		assert(!check.contains("WARNING"));
		await confirm(phone, filename);
		if (cancel) {
			await phone.waitText("KB/s");
			const deadline = Date.now() + 30000;
			while (!(await phone.memory(0xa0000000 + first, marker.length)).equals(marker)) {
				assert(Date.now() < deadline, "First marker missing");
				await delay(200);
			}
			await phone.press("Cancel");
			await phone.waitScreen("Cancelled", "Stopped before", 60);
			marker.copy(expected, first);
		} else {
			if (name == "keep-bootcore")
				await phone.waitScreen("Restore", "KB/s");
			if (name == "cancel-restore-verification") {
				await phone.waitTitle("Verify", 300);
				await phone.press("Cancel");
				await phone.waitScreen("Cancelled", "Writing finished.");
			} else {
				await done(phone);
			}
			const source = modified();
			if (choice == "FFS_1") {
				source.copy(expected, 0x3a00000, 0x3a00000, 0x3f00000);
			} else {
				const offset = choice == preserve ? BLOCK : 0;
				source.copy(expected, offset, offset);
			}
		}
		await phone.shot("result");
		await phone.stop();
		assert(readFileSync(phone.flash).equals(expected), "Unexpected NOR contents after " + name);
	});
}

scenario("layout", () => {
	const layout = readFileSync(image);
	layout.fill(255, 0x2880000 - 32, 0x2880000);
	const region = Buffer.from(layout.subarray(0x3a00000, 0x3f00000));
	region.write("REGION-WRITE-OK!", 0x100);
	return { card: { ...fat32, files: {
		"LAYOUT.BIN": layout, "ZERO5M.BIN": Buffer.alloc(5 << 20), "SHORT.BIN": Buffer.alloc(4096),
		"backup/EL71_FFS_1_20260101_000000.bin": region,
	} } };
}, async phone => {
	await choose(phone, "LAYOUT.BIN", "FFS_0");
	const refused = await phone.waitTitle("Cannot write region", 60);
	assert(refused.contains("A2840000") && refused.contains("A2880000"));
	await phone.press("Mark");
	await choose(phone, "LAYOUT.BIN", preserve);
	await phone.waitTitle("Layout differs", 60);
	await phone.press("Back");
	for (const name of ["ZERO5M.BIN", "SHORT.BIN"]) {
		await browser(phone);
		await phone.select(name);
		await phone.waitScreen("Unknown image", "No region matches", 40);
		await phone.press("Mark");
	}
	await browser(phone);
	await phone.select("backup/");
	await phone.waitTitle("/backup");
	await phone.select("EL71_FFS_1_", true);
	const screen = await phone.waitText("Region file for FFS_1", 40);
	assert(screen.contains("A3A00000"));
	await phone.press("Start");
	await phone.waitText("Do not remove the battery", 60);
	await phone.press("Start");
	await done(phone);
	assert.equal((await phone.memory(0xa3a00100, 16)).toString(), "REGION-WRITE-OK!");
});

scenario("sdxc-exfat", () => ({
	card: { format: "exfat", sizeMiB: 65536, files: { [file]: modified() } },
}), async phone => {
	await choose(phone, file, "FFS_1");
	await confirm(phone, file);
	await done(phone);
	assert((await phone.memory(0xa3a00010, marker.length)).equals(marker));
	await phone.press("Mark");
	await verifyBackups(phone, ["EELITE"], "exfat");
});

function modified() {
	const bytes = readFileSync(image);
	for (const offset of [first, 0x2000000, 0x2041234, 0x3a00010])
		marker.copy(bytes, offset);
	return bytes;
}

async function browser(phone: Recovery) {
	await phone.waitTitle("Emergency Recovery");
	await phone.select("Restore from SD card");
	return phone.waitTitle("/", 40);
}

async function choose(phone: Recovery, name: string, choice: string) {
	await browser(phone);
	await phone.select(name);
	const screen = await phone.wait(name, s => s.title(name) && s.softkey("Continue"), 60);
	await phone.press("Start");
	await phone.waitTitle("What to write", 60);
	await phone.select(choice);
	return screen;
}

async function confirm(phone: Recovery, name: string) {
	await phone.waitScreen(name, "Do not remove the battery", 60);
	await phone.press("Start");
}

async function done(phone: Recovery) {
	const screen = await phone.wait("restore result", s => (s.title("Restore") && s.contains("Done.")) ||
		s.title("Cancelled") || s.title("Writing failed") || s.title("Verification failed"), 600);
	assert(screen.title("Restore") && screen.contains("MD5 verified."));
}
