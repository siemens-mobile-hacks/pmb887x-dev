import assert from "node:assert/strict";
import { closeSync, openSync, readFileSync, writeSync } from "node:fs";
import { setTimeout as delay } from "node:timers/promises";
import { STUB } from "./Recovery.ts";
import { selectBackup, verifyBackups } from "./backup.ts";
import { readBackups } from "./card.ts";
import { image, model, scenario } from "./fixture.ts";

scenario("backup-regions", () => ({ card: { sizeMiB: 512, format: 32 } }),
	phone => verifyBackups(phone, ["FULLFLASH", "EELITE", "FFS_1"], 32), model != "E71");

scenario("exfat-small-cluster", () => ({ card: { sizeMiB: 256, format: "exfat", cluster: 4096 } }),
	phone => verifyBackups(phone, ["EELITE", "FFS_1"], "exfat"));

scenario("mmc", () => ({
	card: { sizeMiB: 512, format: 32, files: { "el71.bin": image } }, args: ["--sdcard-type", "mmc"],
}), async phone => {
	await phone.select("Restore from SD card");
	await phone.waitScreen("/", "el71.bin");
	await phone.press("Back");
	await verifyBackups(phone, ["EELITE"], 32);
});

scenario("cancel-backup", () => ({ card: { sizeMiB: 512, format: 32 } }), async phone => {
	await selectBackup(phone, ["FULLFLASH"]);
	await phone.press("Start");
	await phone.waitText("KB/s");
	await delay(3000);
	await phone.press("Cancel");
	await phone.waitScreen("Backup", "Cancelled", 60);
	await phone.stop();
	assert.equal(readBackups(phone.card, 32).size, 0);
});

scenario("backup-no-space", () => ({ card: { sizeMiB: 16 } }), async phone => {
	await selectBackup(phone, ["EELITE", "FULLFLASH"]);
	await phone.press("Start");
	const screen = await phone.waitScreen("Backup", "Card I/O error.", 120);
	assert(!screen.contains("saved"));
	await phone.stop();
	assert.equal(readBackups(phone.card, 16).size, 0);
});

scenario("backup-md5-mismatch", () => ({ card: { sizeMiB: 128 } }), async phone => {
	await selectBackup(phone, ["FULLFLASH"]);
	const signature = readFileSync(STUB).subarray(0, 64);
	assert(!readFileSync(phone.card).includes(signature));
	await phone.press("Start");
	const deadline = Date.now() + 30000;
	let offset = -1;
	while (offset < 0) {
		assert(Date.now() < deadline, "No bootcore data on SD");
		offset = readFileSync(phone.card).indexOf(signature);
		if (offset < 0)
			await delay(250);
	}
	const fd = openSync(phone.card, "r+");
	try {
		assert.equal(writeSync(fd, Buffer.from([signature[0]! ^ 1]), 0, 1, offset), 1);
	} finally {
		closeSync(fd);
	}
	const screen = await phone.waitScreen("Backup", "Backup MD5 mismatch.", 300);
	assert(!screen.contains("FULLFLASH saved"));
	await phone.stop();
	assert.equal(readBackups(phone.card, 16).size, 0);
});
