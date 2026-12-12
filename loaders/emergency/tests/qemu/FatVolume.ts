import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readFileSync, statSync, utimesSync, writeFileSync } from "node:fs";
import { join } from "node:path";
import type { MassStorage } from "./MassStorage.ts";

const MODIFIED = new Date(2021, 4, 17, 12, 34, 56);

export class FatVolume {
	#disk: MassStorage;
	#image: Buffer;
	#file: string;
	#target: string;
	#sample: string;

	constructor(disk: MassStorage, image: Buffer, work: string, name: "SD" | "FFS") {
		this.#disk = disk;
		this.#image = image;
		this.#file = join(work, name + ".img");
		this.#target = this.#file + (name == "SD" ? "@@1M" : "");
		this.#sample = join(work, "sample.bin");
		writeFileSync(this.#file, image);
		if (name == "FFS")
			execFileSync("fsck.fat", ["-n", this.#file]);
	}

	run(tool: string, ...args: string[]) {
		return execFileSync(tool, ["-i", this.#target, ...args], { maxBuffer: this.#image.length });
	}

	put(path: string, data: Buffer) {
		writeFileSync(this.#sample, data);
		utimesSync(this.#sample, MODIFIED, MODIFIED);
		this.run("mcopy", "-m", "-o", this.#sample, path);
	}

	check(path: string, data: Buffer) {
		const result = this.#file + ".out";
		this.run("mcopy", "-o", "-m", path, result);
		assert(readFileSync(result).equals(data), path);
		assert.equal(statSync(result).mtimeMs, MODIFIED.getTime(), path);
		assert.match(this.run("mattrib", path).toString(), /^\s*A\s+R\s/);
	}

	async flush(path: string, expected: Buffer) {
		const next = readFileSync(this.#file);
		const dirty = (i: number) => !next.subarray(i - 512, i).equals(this.#image.subarray(i - 512, i));
		const writes: [number, number][] = [];
		for (let end = next.length; end > 0;) {
			if (!dirty(end)) {
				end -= 512;
				continue;
			}
			let start = end - 512;
			while (start && end - start < 256 * 512 && dirty(start))
				start -= 512;
			const data = next.subarray(start, end);
			await this.#disk.write(start / 512, data);
			const staged = await this.#disk.read(start / 512, data.length / 512);
			assert(staged.equals(data), `WRITE(10) at byte ${start}`);
			writes.push([start, end]);
			end = start;
		}
		assert(writes.length, "Expected FAT changes");
		await this.#disk.sync();
		for (const [start, end] of writes) {
			const bytes = await this.#disk.read(start / 512, (end - start) / 512);
			assert(bytes.equals(next.subarray(start, end)), `SYNCHRONIZE CACHE at byte ${start}`);
		}
		assert(this.run("mtype", path).equals(expected), path);
		this.#image = next;
		return next;
	}
}
