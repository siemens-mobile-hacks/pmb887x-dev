import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { setTimeout as delay } from "node:timers/promises";
import { MassStorage, Sense } from "./MassStorage.ts";
import { test } from "./fixture.ts";

test("reports failed FFS flushes and lets the user retry or discard pending writes", async ({ phone }) => {
	const flash = readFileSync(phone.flash);
	const exits: ("Back" | "Discard")[] = ["Back", "Discard"];
	for (const exit of exits) {
		await phone.select("Mount SD & FFS via USB");
		await phone.usb("SD & FFS", async device => {
			const disk = await MassStorage.open(phone, device, "FFS");
			if (exit == "Back") {
				await disk.checkResetRecovery();
				await disk.checkInterruptedWrite();
			}
			const boot = await disk.read(0);
			const invalid = Buffer.from(boot);
			invalid[13] = 1;
			await disk.writeFua(0, invalid, Sense.WriteError);
			await disk.eject(Sense.WriteError);
			await phone.press("Back");
			await phone.waitText("Sync failed.");
			await phone.softkeys("Discard", "Cancel");
			if (exit == "Back") {
				await phone.press("Cancel");
				await phone.waitText("Press Back to retry.");
				assert.deepEqual(await disk.read(0), invalid);
				await disk.write(0, boot);
			}
		}, exit);
	}
	await phone.select("Start V-Klay via USB");
	await phone.usb("V-Klay", async device => {
		await device.transfer(4, Buffer.from("AT"));
		assert.deepEqual(await device.transfer(0x83, 1), Buffer.from([0xC0]));
		await device.transfer(4, Buffer.from([0x30, 3, 0, 0x41]));
		await delay(2300);
		await device.transfer(4, Buffer.from("AT"));
		assert.deepEqual(await device.transfer(0x83, 1), Buffer.from([0xC0]));
	}, "Back");
	await phone.stop();
	assert(readFileSync(phone.flash).equals(flash), "Invalid FFS metadata reached NOR");
});
