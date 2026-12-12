import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import type { Recovery } from "./Recovery.ts";
import { readBackups, type Card } from "./card.ts";
import { regions } from "./regions.ts";

export async function selectBackup(phone: Recovery, names: string[]) {
	await phone.waitTitle("Emergency Recovery");
	await phone.select("Backup to SD card");
	await phone.waitTitle("Backup to SD card");
	for (const name of names)
		await phone.toggle(name);
}

export async function verifyBackups(phone: Recovery, names: string[], format: Card["format"]) {
	await selectBackup(phone, names);
	await phone.press("Start");
	if (names.includes("FULLFLASH"))
		await phone.waitText("KB/s");
	const screen = await phone.waitScreen("Backup", names.at(-1) + " saved", 900);
	for (const name of names)
		assert(screen.contains(name + " saved (MD5 OK)"), name);
	await phone.stop();
	const backups = readBackups(phone.card, format);
	const files = [...backups.keys()];
	const flash = readFileSync(phone.flash);
	const expected = regions(flash);
	expected.set("FULLFLASH", flash);
	const imei = phone.model == "EL71" ? "358941005120442" : "490154203237518";
	for (const name of names) {
		const pattern = new RegExp("^" + phone.model + "_" + name + "_" + imei + "_[0-9]{8}_[0-9]{6}\\.bin$");
		const matches = files.filter(file => pattern.test(file));
		assert.equal(matches.length, 1, files.join(", "));
		assert(backups.get(matches[0]!)!.equals(expected.get(name)!), name);
	}
}
