import assert from "node:assert/strict";
import { setTimeout as delay } from "node:timers/promises";
import type { UsbIpClient } from "pmb887x-bsp-host/src/UsbIpClient.ts";
import type { Recovery } from "./Recovery.ts";

export enum Sense {
	NoMedium = 0x023A00,
	WriteError = 0x030C00,
	OutOfRange = 0x052100,
	Protected = 0x072700,
}

export class MassStorage {
	#usb: UsbIpClient;
	#lun: number;
	#tag = 0;
	#sectors = 0;

	private constructor(device: UsbIpClient, lun: number) {
		this.#usb = device;
		this.#lun = lun;
	}

	static async open(phone: Recovery, device: UsbIpClient, name: "Fullflash" | "SDCARD" | "FFS") {
		const max = await device.control(0xA1, 0xFE, 0, 0, 1);
		assert.equal(max[0], name == "Fullflash" ? 0 : 1);
		const disk = new MassStorage(device, name == "FFS" ? 1 : 0);
		const label = `${phone.model} ${name}`;
		await phone.waitText(label + "  Read/write");
		const inquiry = await disk.#command(Buffer.from("120000002400", "hex"), 36);
		assert.equal(inquiry.toString("utf8", 8, 16).trimEnd(), "SIEMENS");
		assert.equal(inquiry.toString("utf8", 16, 32).trimEnd(), label);
		const mode = await disk.#command(Buffer.from("1a003f000400", "hex"), 4);
		assert.equal(mode.readUInt8(2) & 0x80, 0);
		const capacity = await disk.#command(Buffer.from("25000000000000000000", "hex"), 8);
		assert.equal(capacity.readUInt32BE(4), 512);
		disk.#sectors = capacity.readUInt32BE() + 1;
		await disk.#command(transfer(false, disk.#sectors - 1, 2), 1024, Sense.OutOfRange);
		return disk;
	}

	async #start(cdb: Buffer, size: number, input: boolean) {
		const cbw = Buffer.alloc(31);
		cbw.writeUInt32LE(0x43425355);
		cbw.writeUInt32LE(++this.#tag, 4);
		cbw.writeUInt32LE(size, 8);
		cbw[12] = input ? 0x80 : 0;
		cbw[13] = this.#lun;
		cbw[14] = cdb.length;
		cdb.copy(cbw, 15);
		await this.#usb.transfer(4, cbw, 60000);
	}

	async #status(residue = 0, expected = 0) {
		const status = await this.#usb.transfer(0x83, 13, 60000);
		assert.equal(status.readUInt32LE(), 0x53425355);
		assert.equal(status.readUInt32LE(4), this.#tag);
		assert.equal(status.readUInt32LE(8), residue);
		assert.equal(status[12], expected);
	}

	async #command(cdb: Buffer, data: Buffer | number = 0, failure?: Sense, residue?: number): Promise<Buffer> {
		const size = typeof data == "number" ? data : data.length;
		await this.#start(cdb, size, typeof data == "number" && size > 0);
		let result: Buffer = Buffer.alloc(0);
		if (typeof data != "number") {
			await this.#usb.transfer(4, data, 60000);
		} else if (size) {
			result = await this.#usb.transfer(0x83, size, 60000);
			assert.equal(result.length, failure ? 0 : size, cdb.toString("hex"));
		}
		await this.#status(residue ?? (failure ? size : 0), failure ? 1 : 0);
		if (failure) {
			const sense = await this.#command(Buffer.from("030000001200", "hex"), 18);
			assert.equal((sense.readUInt8(2) << 16) | sense.readUInt16BE(12), failure, cdb.toString("hex"));
		}
		return result;
	}

	read(start: number, count = 1) {
		return this.#command(transfer(false, start, count), count * 512);
	}

	write(start: number, data: Buffer, failure?: Sense) {
		assert.equal(data.length % 512, 0);
		return this.#command(transfer(true, start, data.length / 512), data, failure);
	}

	writeFua(start: number, data: Buffer, syncError?: Sense.WriteError) {
		assert.equal(data.length % 512, 0);
		const cdb = transfer(true, start, data.length / 512);
		cdb[1] = 8;
		return this.#command(cdb, data, syncError, 0);
	}

	sync(failure?: Sense) {
		return this.#command(Buffer.from("35000000000000000000", "hex"), 0, failure);
	}

	async eject(failure?: Sense.WriteError) {
		await this.#command(Buffer.from("1b0000000200", "hex"), 0, failure);
		await this.#command(Buffer.alloc(6), 0, failure ? undefined : Sense.NoMedium);
	}

	async download() {
		const image = Buffer.alloc(this.#sectors * 512);
		for (let i = 0; i < this.#sectors; i += 256) {
			const data = await this.read(i, Math.min(256, this.#sectors - i));
			data.copy(image, i * 512);
		}
		return image;
	}

	async #reset() {
		await this.#usb.control(0x21, 0xFF, 0, 0, Buffer.alloc(0));
		for (const endpoint of [0x83, 4])
			await this.#usb.control(2, 1, 0, endpoint, Buffer.alloc(0));
	}

	async checkResetRecovery() {
		const sense = await this.#command(Buffer.from("030000001200", "hex"), 18);
		assert.equal(sense[2], 0);
		assert.equal(sense.readUInt16BE(12), 0);
		await this.#start(transfer(false, 0, 1), 512, false);
		await this.#usb.transfer(4, Buffer.alloc(512));
		await this.#status(512, 2);
		await this.#reset();

		const before = await this.read(0);
		await this.#usb.transfer(4, Buffer.alloc(31));
		for (const endpoint of [0x83, 4]) {
			const status = await this.#usb.control(0x82, 0, 0, endpoint, 2);
			assert.equal(status.readUInt16LE(), 1);
		}
		await this.#reset();
		assert.deepEqual(await this.read(0), before);
	}

	async checkInterruptedWrite() {
		const before = await this.read(0, 8);
		await this.#start(transfer(true, 0, 8), before.length, false);
		await this.#usb.transfer(4, Buffer.alloc(2048, 0xA5));
		await this.#reset();
		assert.deepEqual(await this.read(0, 8), before, "Partial WRITE(10) changed sectors after BOT reset");
	}

	async checkReads(phone: Recovery) {
		const ranges: [number, number][] = [[0, 32], [1, 129], [0, 512]];
		for (const [start, count] of ranges) {
			const expected = await this.read(start, count);
			for (let i = 0; i < count; i += 4) {
				const part = await this.read(start + i, Math.min(4, count - i));
				assert(part.equals(expected.subarray(i * 512, i * 512 + part.length)));
			}
			for (let i = 0; i < 3; i++)
				assert((await this.read(start, count)).equals(expected));
			for (const reset of [true, false]) {
				await this.#start(transfer(false, start, count), expected.length, true);
				const read = async (from: number, to: number) => {
					const data = await this.#usb.transfer(0x83, to - from, 60000);
					assert(data.equals(expected.subarray(from, to)), `READ(10) ${start}+${count}`);
				};
				const last = expected.length - 64;
				if (count == 512) {
					await read(0, 64);
					await phone.spinner("read", () => read(64, last));
				} else {
					await read(0, last);
				}
				if (reset) {
					await this.#reset();
				} else {
					await delay(20);
					await read(last, expected.length);
					await this.#status();
				}
			}
		}
	}
}

function transfer(write: boolean, start: number, count: number) {
	const cdb = Buffer.alloc(10);
	cdb[0] = write ? 0x2A : 0x28;
	cdb.writeUInt32BE(start, 2);
	cdb.writeUInt16BE(count, 7);
	return cdb;
}
