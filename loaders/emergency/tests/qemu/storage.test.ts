import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { FatVolume } from "./FatVolume.ts";
import { MassStorage, Sense } from "./MassStorage.ts";
import { test } from "./fixture.ts";
import { regions } from "./regions.ts";

const NAME = "Recovery Пример.bin";

test("preserves SD and FFS files across writes, ejection and remount", async ({ phone }) => {
	const flash = readFileSync(phone.flash);
	const expected = new Map<string, Buffer>();
	let card: Buffer = readFileSync(phone.card);
	const payload = Buffer.alloc(131073);
	for (let i = 0; i < payload.length; i++)
		payload[i] = i ^ (i >> 8) ^ (i >> 16);

	for (const remount of [false, true]) {
		await phone.select("Mount SD & FFS via USB");
		await phone.usb("SD & FFS", async device => {
			const sd = await MassStorage.open(phone, device, "SDCARD");
			const ffs = await MassStorage.open(phone, device, "FFS");
			if (!remount)
				await sd.checkReads(phone);

			for (const disk of [sd, ffs]) {
				const isSD = disk == sd;
				const name = isSD ? "SD" : "FFS";
				console.log(name, remount ? "remount" : "initial read");
				const root = isSD ? "::" : "::/FFS_0";
				const image = await disk.download();
				const volume = new FatVolume(disk, image, phone.work, name);
				if (isSD) {
					assert(image.equals(card), "SD differs from raw image");
				} else {
					assert.equal(image.toString("utf8", 43, 54).trimEnd(), phone.model + " FFS");
					const files = manifest(volume);
					if (remount) {
						assert.deepEqual(files, expected, "Unexpected files or contents after remount");
					} else {
						for (const [path, bytes] of files)
							expected.set(path, bytes);
						expected.set("::/FFS_0/" + NAME, payload.subarray(37, 1099));
						expected.set("::/FFS_1/Empty.bin", Buffer.alloc(0));
						expected.set("::/FFS_2/Moved.bin", payload.subarray(0, 4097));
					}
				}
				if (remount) {
					volume.check(root + "/" + NAME, payload.subarray(37, 1099));
					const listing = volume.run("mdir", "-b", root + "/").toString();
					assert(!listing.includes("Temporary folder") && !listing.includes("Duplicate.bin"));
				} else if (isSD) {
					card = await changeFiles(volume, root, payload);
				} else {
					await changeFiles(volume, root, payload);
					const boot = await disk.read(0);
					const invalid = Buffer.from(boot);
					invalid[13] = 1;
					await disk.write(0, invalid);
					await disk.sync(Sense.WriteError);
					await disk.writeFua(0, boot);
				}
				await disk.eject();
			}
		});
	}
	await phone.stop();
	assert(readFileSync(phone.card).equals(card), "SD writes differ from the backing image");
	const result = readFileSync(phone.flash);
	const ffs = regions(flash).get("FFS")!;
	const start = ffs.byteOffset - flash.byteOffset;
	assert(result.subarray(0, start).equals(flash.subarray(0, start)));
	assert(result.subarray(start + ffs.length).equals(flash.subarray(start + ffs.length)));
	assert(!result.subarray(start, start + ffs.length).equals(ffs));
});

function manifest(volume: FatVolume) {
	const files = new Map<string, Buffer>();
	const listing = volume.run("mdir", "-a", "-b", "-/", "::/").toString();
	for (const path of listing.split("\n")) {
		if (path && !path.endsWith("/"))
			files.set(path, volume.run("mtype", path));
	}
	return files;
}

async function changeFiles(volume: FatVolume, root: string, payload: Buffer) {
	const folder = root + "/Temporary folder";
	const temp = folder + "/New file.bin";
	const copy = root + "/Duplicate.bin";
	const final = root + "/" + NAME;
	volume.run("mmd", folder);
	volume.put(temp, payload.subarray(0, 4097));
	volume.run("mcopy", temp, copy);
	if (root != "::")
		volume.put("::/FFS_1/Empty.bin", Buffer.alloc(0));
	await volume.flush(temp, payload.subarray(0, 4097));
	console.log(root, "created and copied");

	volume.run("mmove", temp, final);
	volume.run("mrd", folder);
	if (root == "::") {
		volume.run("mdel", copy);
	} else {
		volume.run("mmove", copy, "::/FFS_2/Moved.bin");
		volume.put(folder + ".bin", Buffer.alloc(0));
	}
	volume.put(final, payload);
	await volume.flush(final, payload);
	console.log(root, "moved and grown");

	if (root != "::")
		volume.run("mdel", folder + ".bin");
	volume.put(final, payload.subarray(37, 1099));
	volume.run("mattrib", "+r", final);
	return volume.flush(final, payload.subarray(37, 1099));
}
