import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { readdirSync, readFileSync, truncateSync, writeFileSync } from "node:fs";
import { dirname, join } from "node:path";

const PARTITION = "/dev/sda1";
const PARTITION_START = "2048";
const MBR_TYPES = { 16: "6", 32: "c", exfat: "7" };
const env = { ...process.env, MTOOLS_SKIP_CHECK: "1" };

export type Card = {
	sizeMiB?: number;
	format?: 16 | 32 | "exfat";
	cluster?: number;
	files?: Record<string, Buffer | string>;
	recovery?: "missing" | "broken";
};

export function createCard(path: string, options: Card) {
	const { sizeMiB = 32, format = 16, files = {} } = options;
	const size = sizeMiB * 1024 * 1024;
	const sources: Record<string, string> = {};
	for (const [name, content] of Object.entries(files)) {
		if (typeof content == "string") {
			sources[name] = content;
		} else {
			const source = join(dirname(path), "source-" + Object.keys(sources).length);
			writeFileSync(source, content, { flag: "wx" });
			sources[name] = source;
		}
	}
	const elf = join(import.meta.dirname, "../../build/recovery.elf");
	let recovery: string | null = options.recovery == "missing" ? null : elf;
	if (options.recovery == "broken") {
		const bytes = readFileSync(elf);
		bytes.writeUInt32LE(0x7fffffff, 0x18);
		recovery = join(dirname(path), "broken.elf");
		writeFileSync(recovery, bytes);
	}
	if (recovery)
		sources["boot/recovery.elf"] = recovery;

	writeFileSync(path, "", { flag: "wx" });
	truncateSync(path, size);
	execFileSync("sfdisk", ["-q", path], { input: PARTITION_START + ",," + MBR_TYPES[format] + "\n" });
	if (format == "exfat") {
		const args = ["--rw", "--format=raw", "-a", path, "run", ":", "mkfs", "exfat", PARTITION];
		if (options.cluster)
			args.push("blocksize:" + options.cluster);
		args.push(":", "mount-vfs", "", "exfat", PARTITION, "/");
		for (const [name, source] of Object.entries(sources)) {
			const dir = dirname(name);
			if (dir != ".")
				args.push(":", "mkdir-p", "/" + dir);
			args.push(":", "upload", source, "/" + name);
		}
		execFileSync("guestfish", args);
		return;
	}

	execFileSync("mkfs.fat", ["-F", String(format), "--offset", PARTITION_START, path]);
	const directories = new Set<string>();
	for (const [name, source] of Object.entries(sources)) {
		const dir = dirname(name);
		if (dir != "." && !directories.has(dir)) {
			execFileSync("mmd", ["-i", path + "@@1M", "::" + dir], { env });
			directories.add(dir);
		}
		execFileSync("mcopy", ["-i", path + "@@1M", source, "::" + name], { env });
	}
}

export function readBackups(card: string, format: Card["format"]) {
	const fs = format == "exfat" ? "exfat" : "vfat";
	const work = dirname(card);
	const status = execFileSync("guestfish", [
		"--ro", "--format=raw", "-a", card, "run",
		":", "mount-vfs", "ro", fs, PARTITION, "/",
		":", "copy-out", "/backup", work,
		":", "umount-all",
		":", "fsck", fs, PARTITION,
	], { encoding: "utf8" });
	assert.equal(status.trim(), "0", "Filesystem check failed for " + fs);
	const dir = join(work, "backup");
	return new Map(readdirSync(dir).map(name => [name, readFileSync(join(dir, name))]));
}
