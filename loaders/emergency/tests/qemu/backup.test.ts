import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { test } from "./fixture.ts";

test("saves an MD5-verified EELITE backup to SD", async ({ phone }) => {
	await phone.select("Backup to SD card");
	await phone.waitTitle("Backup to SD card");
	await phone.toggle("EELITE");
	await phone.shot("checklist");
	await phone.press("Start");
	await phone.waitText("EELITE saved (MD5 OK)");
	await phone.shot("saved");
	await phone.stop();

	const args = ["-i", phone.card + "@@1M", "::/backup/" + phone.model + "_EELITE_*.bin"];
	const file = execFileSync("mtype", args);
	assert(file.equals(readFileSync(phone.flash).subarray(0x40000, 0x80000)), "EELITE backup differs from NOR");
});
