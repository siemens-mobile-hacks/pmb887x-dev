import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import { MassStorage, Sense } from "./MassStorage.ts";
import { test } from "./fixture.ts";
import { BLOCK, regions } from "./regions.ts";

test("exports NOR through FAT and enforces Bootcore protection on both aliases", async ({ phone }) => {
	const flash = readFileSync(phone.flash);
	const blocks = regions(flash);
	for (const state of ["protected", "enabled", "relocked"]) {
		const unlock = state == "enabled";
		await phone.select("Mount Fullflash via USB");
		await phone.waitTitle("Mount Fullflash via USB");
		await phone.waitText("Enable write to Bootcore");
		if (unlock)
			await phone.press("Mark");
		await phone.softkeys("Start", "Mark", "Back");
		await phone.shot("bootcore-" + state);
		await phone.press("Start");
		if (state == "protected") {
			await phone.waitText("Connecting to USB...");
			await phone.spinner("connecting");
		}
		await phone.usb("Fullflash", async device => {
			await phone.waitText(unlock ? "Bootcore writable" : "Bootcore protected");
			const disk = await MassStorage.open(phone, device, "Fullflash");
			const boot = await disk.read(0);
			assert.equal(boot.toString("utf8", 43, 54).trimEnd(), phone.model);
			const start = 2 + 2 * boot.readUInt16LE(22);
			const root = await disk.read(start - 1);
			assert.equal(root.toString("utf8", 64, 75), "FULLFL~1BIN");
			assert.equal(root.readUInt32LE(92), flash.length);
			assert.equal(root.toString("utf8", 96, 107), "BLOCKS     ");
			const cluster = boot.readUInt8(13);
			const sector = (entry: Buffer) => start + (entry.readUInt16LE(26) - 2) * cluster;
			const directory = await disk.read(sector(root.subarray(96)), cluster);
			const aliases = new Map<string, number>();
			for (let i = 64; directory[i]; i += 32) {
				const entry = directory.subarray(i, i + 32);
				const name = entry.toString("utf8", 0, 8).trimEnd();
				assert.equal(entry.toString("utf8", 8, 11), "BIN");
				assert.equal(entry.readUInt32LE(28), blocks.get(name)?.length, name);
				assert.equal(entry.readUInt8(11) & 1, Number(name == "BCORE" && !unlock));
				aliases.set(name, sector(entry));
			}
			assert.deepEqual(new Set(aliases.keys()), new Set(blocks.keys()));
			const bcore = aliases.get("BCORE")!;
			const data = Buffer.from(flash.subarray(0, 512).map(byte => byte ^ 0x5A));
			if (unlock) {
				await disk.write(bcore, data);
				assert((await disk.read(start)).equals(data));
				await disk.write(start, flash.subarray(0, 512));
				assert((await disk.read(bcore)).equals(flash.subarray(0, 512)));
			} else {
				const ranges: [number, number][] = [[start, 1], [bcore, 1], [start + 511, 2], [bcore - 256, 257]];
				for (const [sector, count] of ranges) {
					const before = await disk.read(sector, count);
					await disk.write(sector, Buffer.alloc(count * 512, data), Sense.Protected);
					assert((await disk.read(sector, count)).equals(before), "Protected write changed data");
				}
			}
			if (state == "protected") {
				await disk.checkReads(phone);
				const file = join(phone.work, "fullflash.fat");
				console.log("Reading the full FAT volume over USB");
				writeFileSync(file, await disk.download());
				execFileSync("fsck.fat", ["-n", file]);
				const files = new Map(blocks).set("FULLFLASH", flash);
				for (const [name, expected] of files) {
					const path = (name == "FULLFLASH" ? "::/" : "::/BLOCKS/") + name + ".bin";
					const content = execFileSync("mtype", ["-i", file, path], { maxBuffer: flash.length + 1 });
					assert(content.equals(expected), path);
				}

				console.log("Compared", ...files.keys());
				const dirty = Buffer.from(boot);
				dirty[37] = 1;
				await disk.write(0, dirty);
				const invalid = Buffer.from(boot);
				invalid[13] = 1;
				await disk.write(0, invalid, Sense.WriteError);
				assert.deepEqual(await disk.read(0), dirty);
				await disk.write(0, boot);
				assert.deepEqual(await disk.read(0), boot);
				root[86] = 0x22;
				await disk.write(start - 1, root);
				assert.deepEqual(await disk.read(start - 1), root);

				const firmware = aliases.get("FIRMWARE")!;
				await disk.write(firmware, data);
				assert.deepEqual(await disk.read(start + 1024), data);
				await disk.write(start + 1024, flash.subarray(2 * BLOCK, 2 * BLOCK + 512));
				assert.deepEqual(await disk.read(firmware), flash.subarray(2 * BLOCK, 2 * BLOCK + 512));
				const offset = 0x1040000 - 512;
				const payload = flash.subarray(offset, offset + 8192);
				for (let i = 0; i < payload.length; i++)
					payload[i] = payload[i]! ^ (i + 1);
				await disk.write(start + offset / 512, payload);
				await disk.sync();
			}
			const offset = 0x1040000 - 1024;
			assert((await disk.read(start + offset / 512, 18)).equals(flash.subarray(offset, offset + 18 * 512)));
			await disk.eject();
		});
	}
	await phone.stop();
	assert(readFileSync(phone.flash).equals(flash), "Fullflash writes differ from NOR");
});
