import { createHash } from "node:crypto";
import { copyFileSync, existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { homedir } from "node:os";
import { basename, join, resolve } from "node:path";
import { createInterface } from "node:readline/promises";

import {
	Flasher89,
	Flasher89Space,
	type Flasher89Chip,
	type Flasher89WritableSpace,
	type IoReadWriteProgress,
} from "@sie-js/serial";
import { vkpDetectContent, vkpNormalize, vkpParse, type VkpParseResult, type VkpWrite } from "@sie-js/vkp";
import { Command, InvalidArgumentError, Option } from "commander";

import { DWD_USB_PATH, readPreloaderCode, waitForUsbDevice } from "./boot.ts";
import { decodeHeader, PLATFORMS, type Platform } from "./header.ts";
import { DEFAULT_FORMAT, findSerialAdapter, openPort } from "./serial.ts";
import { formatHex, parseInteger } from "./utils.ts";

const BSP_DIR = join(import.meta.dirname, "..", "..");
const INITIAL_BAUD_RATE = 115200;
const DEFAULT_SPEED = process.platform == "linux" ? 3250000 : 921600;
const AMD_COMMAND_SET = 0x0002;
const SPACES: Record<Space, Flasher89Space> = {
	main: Flasher89Space.MAIN,
	efa: Flasher89Space.EFA,
	otp: Flasher89Space.OTP,
};
const WRITABLE_SPACES: Record<WritableSpace, Flasher89WritableSpace> = {
	main: Flasher89Space.MAIN,
	efa: Flasher89Space.EFA,
};
const SIZE_UNITS: Record<string, number> = { "": 1, K: 1024, M: 1024 * 1024 };
const CFI_DUMP_LINE_WORDS = 32;
const TERMINAL_PROGRESS_INTERVAL_MS = 200;
const LOG_PROGRESS_INTERVAL_MS = 5000;
const BLANK_BYTE = 0xFF;
const PATCH_LOG_DIR = join(getConfigDir(), "flasher89", "patches");
const INTEL_IMEI_OTP_OFFSET = 0x14;
const AMD_IMEI_OTP_OFFSET = 0x100;
const IMEI_OTP_SIZE = 8;
const IMEI_OTP_END = 0xFF;
const MISMATCH_PREVIEW_SIZE = 16;

type Space = "main" | "efa" | "otp";

type WritableSpace = "main" | "efa";

type PatchAction = "apply" | "revert";

type Options = {
	platform?: Platform;
	image?: string;
	bkey?: Buffer;
	device?: string;
	usb?: boolean;
	speed: number;
	yes?: boolean;
	json?: boolean;
};

type RangeOptions = {
	addr?: number;
	size?: number;
	space: Space;
};

type Range = {
	space: Flasher89Space;
	address: number;
	size: number;
};

type Block = {
	address: number;
	size: number;
};

type PatchOptions = {
	in: string;
	force?: boolean;
	dryRun?: boolean;
};

type PatchRange = {
	address: number;
	original: Buffer;
	data: Buffer;
};

type Task = {
	warning?: string;
	run: (flasher: Flasher89, chips: Flasher89Chip[]) => Promise<void>;
};

let task: Task | undefined;
let isProgressLineOpen = false;
const program = new Command()
	.name("flasher89")
	.description("Read and write CFI flash of a PMB887X phone.")
	.addOption(new Option("--platform <platform>", "phone platform (default: from BOARD, apoxi for --usb)")
		.choices(PLATFORMS))
	.option("--bkey <hex>", "Siemens preloader boot key (32 hex digits)", parseBootKey)
	.option("--image <file>", "flasher89 image to load instead of boot/flasher89-<platform>.bin")
	.addOption(new Option("-d, --device <path>", "serial port, tcp://, unix:// or webusb:// path (default: auto)")
		.conflicts("usb"))
	.option("--usb", `use the USB DWD interface (${DWD_USB_PATH})`)
	.addOption(new Option("-s, --speed <baud>", "baud rate").argParser(parseNumber).default(DEFAULT_SPEED))
	.option("-y, --yes", "do not ask before writing or erasing")
	.option("--json", "print info and search results as JSON")
	.showHelpAfterError();
program.command("info")
	.description("print flash chips")
	.action(() => {
		task = { run: async (flasher, chips) => printInfo(chips, await readImei(flasher, chips)) };
	});
addRangeOptions(program.command("read").description("read a flash range into a file"))
	.requiredOption("-o, --out <file>", "output file")
	.action((options: RangeOptions & { out: string }) => {
		task = { run: (flasher, chips) => readRange(flasher, resolveRange(chips, options), options.out) };
	});
program.command("write")
	.description("write a file into the flash")
	.requiredOption("-i, --in <file>", "input file")
	.addOption(new Option("-a, --addr <address>", "start address (default: start of the flash)")
		.argParser(parseAddress))
	.addOption(new Option("--space <space>", "address space").choices(Object.keys(WRITABLE_SPACES)).default("main"))
	.option("--backup <dir>", "save the blocks that are about to change into this directory")
	.action((options: { in: string; addr?: number; space: WritableSpace; backup?: string }) => {
		const data = readFileSync(options.in);
		task = {
			warning: `Write ${options.in} (${data.length} bytes) to ${describeTarget(options.space, options.addr)}?`,
			run: async (flasher, chips) => {
				const range = resolveRange(chips, { ...options, size: data.length });
				if (options.backup !== undefined)
					await backupBlocks(flasher, chips, range, options.backup);
				await writeData(flasher, WRITABLE_SPACES[options.space], range.address, data);
			},
		};
	});
program.command("verify")
	.description("compare the flash with a file by the MD5 of each block")
	.requiredOption("-i, --in <file>", "file to compare with")
	.addOption(new Option("-a, --addr <address>", "start address (default: start of the flash)")
		.argParser(parseAddress))
	.addOption(new Option("--space <space>", "address space").choices(Object.keys(SPACES)).default("main"))
	.action((options: { in: string; addr?: number; space: Space }) => {
		const data = readFileSync(options.in);
		task = {
			run: (flasher, chips) => {
				return verifyRange(flasher, chips, resolveRange(chips, { ...options, size: data.length }), data);
			},
		};
	});
program.command("erase")
	.description("fill a flash range with 0xFF")
	.addOption(new Option("-a, --addr <address>", "start address").argParser(parseAddress).makeOptionMandatory())
	.addOption(new Option("-n, --size <size>", "size, with an optional K or M suffix").argParser(parseSize)
		.makeOptionMandatory())
	.addOption(new Option("--space <space>", "address space").choices(Object.keys(WRITABLE_SPACES)).default("main"))
	.action((options: { addr: number; size: number; space: WritableSpace }) => {
		task = {
			warning: `Erase ${options.size} bytes of ${describeTarget(options.space, options.addr)}?`,
			run: (flasher, chips) => {
				const range = resolveRange(chips, options);
				const blank = Buffer.alloc(range.size, BLANK_BYTE);
				return writeData(flasher, WRITABLE_SPACES[options.space], range.address, blank);
			},
		};
	});
addRangeOptions(program.command("md5").description("print the MD5 of a flash range"))
	.action((options: RangeOptions) => {
		task = {
			run: async (flasher, chips) => {
				const range = resolveRange(chips, options);
				console.log((await flasher.hash(range.space, range.address, range.size)).toString("hex"));
			},
		};
	});
addRangeOptions(program.command("blank").description("check that a flash range is erased"))
	.action((options: RangeOptions) => {
		task = {
			run: async (flasher, chips) => {
				const range = resolveRange(chips, options);
				console.log(await flasher.isBlank(range.space, range.address, range.size) ? "blank" : "not blank");
			},
		};
	});
addRangeOptions(program.command("search").description("find a byte pattern in a flash range"))
	.requiredOption("-p, --pattern <pattern>", "hex bytes, ? for any nibble, [01.] for bits: \"1E FF 2? [.1......]\"")
	.addOption(new Option("--align <bytes>", "match address alignment").argParser(parseNumber).default(1))
	.action((options: RangeOptions & { pattern: string; align: number }) => {
		const { pattern, mask } = parsePattern(options.pattern);
		task = {
			run: (flasher, chips) => searchPattern(flasher, resolveRange(chips, options), pattern, mask, options.align),
		};
	});
program.command("dump-cfi")
	.description("print the CFI dump of a flash chip in the hwdb/chip/flash/cfi format")
	.addOption(new Option("-a, --addr <address>", "any address inside the chip (default: first chip)")
		.argParser(parseAddress))
	.action((options: { addr?: number }) => {
		task = {
			run: async (flasher, chips) => {
				console.log(formatCfiDump(await flasher.dumpCfi(options.addr ?? getFirstChip(chips).address)));
			},
		};
	});
program.command("backup")
	.description("save the main array, EFA, OTP and CFI of every chip into a directory")
	.requiredOption("--dir <dir>", "output directory")
	.action((options: { dir: string }) => {
		task = { run: (flasher, chips) => backupFlash(flasher, chips, options.dir) };
	});
program.command("restore")
	.description("write the main array and EFA of every chip from a backup directory")
	.requiredOption("--dir <dir>", "directory made by backup")
	.action((options: { dir: string }) => {
		task = {
			warning: `Restore the main array and EFA from ${options.dir}?`,
			run: (flasher, chips) => restoreFlash(flasher, chips, options.dir),
		};
	});
addPatchCommand(program.command("apply").description("apply a VKP patch"), false);
addPatchCommand(program.command("revert").description("undo a VKP patch"), true);
program.parse();
const globalOptions = program.opts<Options>();

let status = 0;
try {
	if (task === undefined)
		throw new Error("no command given");

	let devicePath = globalOptions.usb ? DWD_USB_PATH : globalOptions.device;
	const isUsb = devicePath?.startsWith("webusb:") ?? false;
	const { platform, image } = loadImage(globalOptions, isUsb);
	if (task.warning !== undefined && !globalOptions.yes && !(await askConfirmation(task.warning)))
		throw new Error("cancelled");

	if (devicePath === undefined) {
		const adapter = await findSerialAdapter();
		console.error(`Using UART adapter: ${adapter.description}`);
		devicePath = adapter.path;
	}
	if (isUsb) {
		console.error(`Waiting for USB device ${devicePath}...`);
		await waitForUsbDevice(devicePath, globalOptions.usb ?? false);
	}
	const port = await openPort(devicePath, INITIAL_BAUD_RATE, DEFAULT_FORMAT);
	try {
		const flasher = new Flasher89(port);
		console.error("Waiting for BootROM...");
		await flasher.connect({
			platform,
			preloaderCode: readPreloaderCode,
			flasherCode: () => image,
			...(globalOptions.bkey && { bootKey: globalOptions.bkey }),
		});
		if (!isUsb)
			await flasher.setSpeed(globalOptions.speed);
		console.error(`Flasher ready, CPU ID 0x${formatHex(flasher.getInfo().chipId, 8)}`);
		await task.run(flasher, await flasher.getFlashInfo());
		await flasher.disconnect();
	} finally {
		await port.close();
	}
} catch (error) {
	finishProgress();
	console.error(error instanceof Error ? error.message : String(error));
	status = 1;
}
await new Promise((resolve) => process.stdout.write("", resolve));
process.exit(status);

function addRangeOptions(command: Command) {
	return command
		.addOption(new Option("-a, --addr <address>", "start address (default: start of the flash)")
			.argParser(parseAddress))
		.addOption(new Option("-n, --size <size>", "size, with an optional K or M suffix (default: to the end)")
			.argParser(parseSize))
		.addOption(new Option("--space <space>", "address space").choices(Object.keys(SPACES)).default("main"));
}

function addPatchCommand(command: Command, isRevert: boolean) {
	command
		.requiredOption("-i, --in <file>", "VKP patch")
		.option("--force", "write even where the flash does not match the patch")
		.option("--dry-run", "check the patch against the flash without writing")
		.action((options: PatchOptions) => {
			let patch: VkpParseResult;
			try {
				patch = readPatch(options.in);
			} catch (error) {
				command.error(error instanceof Error ? error.message : String(error));
			}
			const run: Task["run"] = (flasher, chips) => patchFlash(flasher, chips, patch, isRevert, options);
			const warning = `${isRevert ? "Revert" : "Apply"} ${options.in} (${patch.writes.length} writes)?`;
			task = options.dryRun ? { run } : { warning, run };
		});
}

function parseAddress(text: string) {
	if (!/^(0x)?[0-9a-f]+$/i.test(text))
		throw new InvalidArgumentError("Not a hexadecimal address.");
	return parseInt(text, 16);
}

function parseBootKey(text: string) {
	if (!/^[0-9a-f]{32}$/i.test(text))
		throw new InvalidArgumentError("Not 32 hexadecimal digits.");
	return Buffer.from(text, "hex");
}

function parseNumber(text: string) {
	const number = parseInteger(text);
	if (number === undefined)
		throw new InvalidArgumentError("Not a number.");
	return number;
}

function parseSize(text: string) {
	const match = /^(0x[0-9a-f]+|[0-9]+)([KM]?)$/i.exec(text);
	const unit = match === null ? undefined : SIZE_UNITS[match[2]!.toUpperCase()];
	if (match === null || unit === undefined)
		throw new InvalidArgumentError("Not a size.");
	return Number(match[1]) * unit;
}

function parsePattern(text: string) {
	const pattern: number[] = [];
	const mask: number[] = [];
	const tokens = text.match(/\[[01.]{8}\]|[0-9a-fA-F?]{2}|[^\s,]/g) ?? [];
	for (const token of tokens) {
		if (token.length == 1)
			throw new Error(`unexpected "${token}" in the pattern`);

		const isBits = token.startsWith("[");
		const digits = isBits ? token.slice(1, -1) : token;
		const wildcard = isBits ? "." : "?";
		const radix = isBits ? 2 : 16;
		pattern.push(parseInt(digits.replaceAll(wildcard, "0"), radix));
		mask.push(parseInt(digits.replace(/[^.?]/g, isBits ? "1" : "F").replaceAll(wildcard, "0"), radix));
	}
	if (pattern.length == 0)
		throw new Error("the pattern is empty");
	return { pattern: Buffer.from(pattern), mask: Buffer.from(mask) };
}

function describeTarget(space: Space, address: number | undefined) {
	const place = address === undefined ? "the start" : `0x${formatHex(address, 8)}`;
	return space == "main" ? `the main array at ${place}` : `the ${space.toUpperCase()} at ${place}`;
}

function decodePatchText(raw: Buffer) {
	try {
		return new TextDecoder("utf-8", { fatal: true }).decode(raw).replace(/\r\n?/g, "\n");
	} catch {
		return vkpNormalize(raw);
	}
}

function readPatch(file: string) {
	const text = decodePatchText(readFileSync(file));
	if (vkpDetectContent(text) == "RTF")
		throw new Error(`${file} is an RTF document, save the patch as plain text`);

	const patch = vkpParse(text, { allowEmptyOldData: true });
	for (const warning of patch.warnings)
		console.error(`${file}: warning: ${warning.message}`);
	for (const error of patch.errors)
		console.error(`${file}: error: ${error.message}`);
	if (!patch.valid)
		throw new Error(`${file} is not a valid patch`);
	if (patch.writes.length == 0)
		throw new Error(`${file} has no patch data`);
	return patch;
}

function getConfigDir() {
	if (process.platform == "win32")
		return process.env.APPDATA || join(homedir(), "AppData", "Roaming");
	if (process.platform == "darwin")
		return join(homedir(), "Library", "Application Support");
	return process.env.XDG_CONFIG_HOME || join(homedir(), ".config");
}

function formatLogTime(date: Date) {
	const pad = (value: number) => String(value).padStart(2, "0");
	return `${date.getFullYear()}-${pad(date.getMonth() + 1)}-${pad(date.getDate())}_` +
		`${pad(date.getHours())}-${pad(date.getMinutes())}-${pad(date.getSeconds())}`;
}

function readBoardPlatform(board: string): Platform {
	const headerPath = join(BSP_DIR, "lib", "gen", `board_${board.replaceAll("-", "_")}.h`);
	if (!existsSync(headerPath))
		throw new Error(`unknown BOARD ${board}`);
	return /BOARD_PLATFORM_APOXI\b/.test(readFileSync(headerPath, "utf8")) ? "apoxi" : "siemens";
}

function loadImage(options: Options, isUsb: boolean) {
	if (options.image !== undefined) {
		const image = readFileSync(options.image);
		const header = decodeHeader(image);
		if (header === undefined)
			throw new Error(`${options.image} has no PMB887X header`);
		if (options.platform !== undefined && options.platform != header.platform)
			throw new Error(`${options.image} is built for ${header.platform}, not for ${options.platform}`);
		return { platform: header.platform, image };
	}

	let platform = options.platform;
	if (platform === undefined && isUsb)
		platform = "apoxi";
	if (platform === undefined && process.env.BOARD !== undefined)
		platform = readBoardPlatform(process.env.BOARD);
	if (platform === undefined)
		throw new Error("set --platform or BOARD: a flasher for the wrong platform powers the phone off");

	const imagePath = join(BSP_DIR, "boot", `flasher89-${platform}.bin`);
	if (!existsSync(imagePath))
		throw new Error(`${imagePath} is missing, run loaders/flasher89/build.sh`);
	return { platform, image: readFileSync(imagePath) };
}

async function askConfirmation(question: string) {
	if (!process.stdin.isTTY)
		throw new Error("pass --yes to write or erase without a terminal");

	const terminal = createInterface({ input: process.stdin, output: process.stderr });
	const answer = await terminal.question(`${question} [y/N] `);
	terminal.close();
	return /^y(es)?$/i.test(answer.trim());
}

function getFirstChip(chips: Flasher89Chip[]) {
	const chip = chips[0];
	if (chip === undefined)
		throw new Error("no flash chip found");
	return chip;
}

function getSpaceSize(chip: Flasher89Chip, space: Flasher89Space) {
	switch (space) {
		case Flasher89Space.MAIN:
			return chip.size;
		case Flasher89Space.EFA:
			return chip.efaSize;
		case Flasher89Space.OTP:
			return chip.otpSize;
	}
}

function resolveRange(chips: Flasher89Chip[], options: RangeOptions): Range {
	const space = SPACES[options.space];
	const address = options.addr ?? getFirstChip(chips).address;
	const chip = chips.find((candidate) => {
		return address >= candidate.address && address - candidate.address < getSpaceSize(candidate, space);
	});
	if (chip === undefined)
		throw new Error(`0x${formatHex(address, 8)} is outside the ${options.space} space`);

	let end = chip.address + getSpaceSize(chip, space);
	if (space == Flasher89Space.MAIN) {
		for (const next of chips) {
			if (next.address == end)
				end += next.size;
		}
	}

	const availableSize = end - address;
	if (options.size !== undefined && options.size > availableSize)
		throw new Error(`${options.size} bytes do not fit: ${availableSize} bytes left in the ${options.space} space`);
	return { space, address, size: options.size ?? availableSize };
}

function listBlocks(chips: Flasher89Chip[], range: Range) {
	const blocks: Block[] = [];
	for (const chip of chips) {
		let regions = chip.regions;
		if (range.space == Flasher89Space.EFA)
			regions = [{ addr: chip.address, size: chip.efaSize, eraseSize: chip.efaBlockSize }];
		if (range.space == Flasher89Space.OTP)
			regions = [{ addr: chip.address, size: chip.otpSize, eraseSize: chip.otpSize }];

		for (const region of regions) {
			for (let address = region.addr; address < region.addr + region.size; address += region.eraseSize) {
				if (address < range.address + range.size && address + region.eraseSize > range.address)
					blocks.push({ address, size: region.eraseSize });
			}
		}
	}
	return blocks;
}

function mergeBlocks(blocks: Block[]) {
	const merged: Block[] = [];
	for (const block of blocks.toSorted((a, b) => a.address - b.address)) {
		const last = merged.at(-1);
		if (last !== undefined && block.address <= last.address + last.size) {
			last.size = Math.max(last.size, block.address + block.size - last.address);
		} else {
			merged.push({ ...block });
		}
	}
	return merged;
}

function listPatchBlocks(chips: Flasher89Chip[], patch: VkpParseResult, flashAddress: number) {
	const blocks = patch.writes.flatMap((write) => {
		const range = resolveRange(chips, { addr: flashAddress + write.addr, size: write.size, space: "main" });
		return listBlocks(chips, range);
	});
	return mergeBlocks(blocks);
}

function getFlashData(ranges: PatchRange[], address: number, size: number) {
	const range = ranges.find((candidate) => {
		return address >= candidate.address && address < candidate.address + candidate.data.length;
	});
	if (range === undefined)
		throw new Error(`0x${formatHex(address, 8)} is outside the read blocks`);
	return range.data.subarray(address - range.address, address - range.address + size);
}

function listChangedRanges(chips: Flasher89Chip[], range: PatchRange): PatchRange[] {
	const blocks = listBlocks(chips, { space: Flasher89Space.MAIN, address: range.address, size: range.data.length });
	const changedBlocks = blocks.filter((block) => {
		const offset = block.address - range.address;
		const data = range.data.subarray(offset, offset + block.size);
		return !data.equals(range.original.subarray(offset, offset + block.size));
	});
	return mergeBlocks(changedBlocks).map((block) => {
		const offset = block.address - range.address;
		return {
			address: block.address,
			original: range.original.subarray(offset, offset + block.size),
			data: range.data.subarray(offset, offset + block.size),
		};
	});
}

function formatBytes(data: Buffer) {
	return [...data].map((byte) => formatHex(byte, 2)).join(" ");
}

function printMismatch(write: VkpWrite, flashData: Buffer, expected: Buffer) {
	let offset = 0;
	while (flashData[offset] == expected[offset])
		offset++;
	const flashBytes = formatBytes(flashData.subarray(offset, offset + MISMATCH_PREVIEW_SIZE));
	const patchBytes = formatBytes(expected.subarray(offset, offset + MISMATCH_PREVIEW_SIZE));
	console.error(`0x${formatHex(write.addr + offset, 8)} (line ${write.loc.line}): the flash has ${flashBytes}, ` +
		`the patch expects ${patchBytes}`);
}

function printProgress(verb: string, progress: IoReadWriteProgress) {
	const speed = (progress.speed / 1024).toFixed(0);
	const remaining = Number.isFinite(progress.remaining) ? `, ${progress.remaining.toFixed(0)} s left` : "";
	const text = `${verb} ${progress.percent.toFixed(0)}%, ${progress.cursor} / ${progress.total}, ${speed} KiB/s, ` +
		`${progress.errors} errors${remaining}`;
	if (process.stderr.isTTY) {
		process.stderr.write(`\r${text}\x1b[K`);
		isProgressLineOpen = true;
	} else {
		console.error(text);
	}
}

function getProgressOptions(verb: string) {
	return {
		onProgress: (progress: IoReadWriteProgress) => printProgress(verb, progress),
		progressInterval: process.stderr.isTTY ? TERMINAL_PROGRESS_INTERVAL_MS : LOG_PROGRESS_INTERVAL_MS,
	};
}

function finishProgress() {
	if (isProgressLineOpen)
		process.stderr.write("\n");
	isProgressLineOpen = false;
}

function formatCfiDump(words: number[]) {
	const lines = ["# From real device"];
	for (let offset = 0; offset < words.length; offset += CFI_DUMP_LINE_WORDS)
		lines.push(words.slice(offset, offset + CFI_DUMP_LINE_WORDS).map((word) => formatHex(word, 4)).join(" "));
	return lines.join("\n");
}

function getMd5(data: Buffer) {
	return createHash("md5").update(data).digest("hex");
}

function printInfo(chips: Flasher89Chip[], imei: string | undefined) {
	if (globalOptions.json) {
		console.log(JSON.stringify({ imei: imei ?? null, chips }, null, "\t"));
		return;
	}
	console.log(`IMEI: ${imei ?? "unknown"}`);
	for (const [index, chip] of chips.entries()) {
		const pid = chip.commandSet == AMD_COMMAND_SET ? chip.pid : chip.pid.slice(0, 1);
		const id = [chip.vid, ...pid].map((word) => formatHex(word, 4)).join(":");
		console.log(`chip ${index}: 0x${formatHex(chip.address, 8)}, ${chip.size / 1024 / 1024} MiB, CS${chip.cs}, ` +
			`${id}, command set 0x${formatHex(chip.commandSet, 4)}, write buffer ${chip.writeBufferSize} bytes, ` +
			`OTP ${chip.otpSize} bytes`);
		for (const region of chip.regions)
			console.log(`  ${region.size / region.eraseSize} x 0x${formatHex(region.eraseSize, 5)}`);
		if (chip.efaSize == 0) {
			console.log("  no EFA");
		} else {
			console.log(`  EFA: ${chip.efaSize / chip.efaBlockSize} x 0x${formatHex(chip.efaBlockSize, 5)}`);
		}
	}
}

async function readData(flasher: Flasher89, range: Range) {
	const { buffer } = await flasher.readFlash(range.space, range.address, range.size, getProgressOptions("read"));
	finishProgress();
	return buffer;
}

async function readRange(flasher: Flasher89, range: Range, file: string) {
	const started = performance.now();
	const data = await readData(flasher, range);
	writeFileSync(file, data);

	const seconds = (performance.now() - started) / 1000;
	console.error(`read ${range.size} bytes in ${seconds.toFixed(1)} s, MD5 ${getMd5(data)}`);
}

async function writeData(flasher: Flasher89, space: Flasher89WritableSpace, address: number, data: Buffer) {
	const started = performance.now();
	const result = await flasher.writeFlash(space, address, data, getProgressOptions("written"));
	finishProgress();

	const seconds = (performance.now() - started) / 1000;
	console.error(`written ${result.written} bytes in ${seconds.toFixed(1)} s, ${result.errors} errors`);
}

function saveBackup(dir: string, address: number, data: Buffer) {
	mkdirSync(dir, { recursive: true });
	const file = join(dir, `backup-${formatHex(address, 8)}-${formatHex(data.length, 8)}.bin`);
	writeFileSync(file, data);
	console.error(`saved ${data.length} bytes to ${file}`);
}

async function readImei(flasher: Flasher89, chips: Flasher89Chip[]) {
	const chip = getFirstChip(chips);
	const offset = chip.commandSet == AMD_COMMAND_SET ? AMD_IMEI_OTP_OFFSET : INTEL_IMEI_OTP_OFFSET;
	if (chip.otpSize < offset + IMEI_OTP_SIZE)
		return undefined;

	const { buffer } = await flasher.readFlash(Flasher89Space.OTP, chip.address + offset, IMEI_OTP_SIZE);
	const digits = [...buffer.subarray(0, IMEI_OTP_SIZE - 1)].map((byte) => `${byte & 0x0F}${byte >> 4}`).join("");
	if (buffer[IMEI_OTP_SIZE - 1] != IMEI_OTP_END || !/^[0-9]{14}$/.test(digits))
		return undefined;

	let sum = 0;
	for (const [index, digit] of [...digits].entries()) {
		const value = Number(digit) * (index % 2 + 1);
		sum += value > 9 ? value - 9 : value;
	}
	return `${digits}${(10 - (sum % 10)) % 10}`;
}

function createPatchLog(patchFile: string, action: PatchAction, changes: PatchRange[]) {
	const name = `${formatLogTime(new Date())}_${action}_${basename(patchFile).replace(/\.vkp$/i, "")}`;
	const dir = join(PATCH_LOG_DIR, name);
	mkdirSync(dir, { recursive: true });
	copyFileSync(patchFile, join(dir, basename(patchFile)));
	for (const change of changes)
		saveBackup(dir, change.address, change.original);
	return dir;
}

async function backupBlocks(flasher: Flasher89, chips: Flasher89Chip[], range: Range, dir: string) {
	const blocks = listBlocks(chips, range);
	const first = blocks[0];
	const last = blocks[blocks.length - 1];
	if (first === undefined || last === undefined)
		throw new Error("nothing to back up");

	const size = last.address + last.size - first.address;
	saveBackup(dir, first.address, await readData(flasher, { space: range.space, address: first.address, size }));
}

async function verifyRange(flasher: Flasher89, chips: Flasher89Chip[], range: Range, data: Buffer) {
	let mismatchCount = 0;
	for (const block of listBlocks(chips, range)) {
		const start = Math.max(block.address, range.address);
		const end = Math.min(block.address + block.size, range.address + range.size);
		const expected = getMd5(data.subarray(start - range.address, end - range.address));
		const actual = (await flasher.hash(range.space, start, end - start)).toString("hex");
		if (actual != expected) {
			mismatchCount++;
			console.log(`0x${formatHex(block.address, 8)}`);
		}
	}
	if (mismatchCount != 0)
		throw new Error(`${mismatchCount} blocks differ`);
	console.error("the flash matches the file");
}

async function searchPattern(flasher: Flasher89, range: Range, pattern: Buffer, mask: Buffer, alignment: number) {
	const result = await flasher.search(range.space, range.address, range.size, pattern, mask, alignment);
	if (globalOptions.json) {
		console.log(JSON.stringify(result));
		return;
	}
	for (const address of result.addresses)
		console.log(`0x${formatHex(address, 8)}`);

	const shown = result.matchCount > result.addresses.length ? `, first ${result.addresses.length} shown` : "";
	console.error(`${result.matchCount} matches${shown}`);
}

async function backupFlash(flasher: Flasher89, chips: Flasher89Chip[], dir: string) {
	mkdirSync(dir, { recursive: true });
	writeFileSync(join(dir, "info.json"), JSON.stringify(chips, null, "\t"));
	for (const [index, chip] of chips.entries()) {
		for (const [name, space] of Object.entries(SPACES)) {
			const size = getSpaceSize(chip, space);
			if (size == 0)
				continue;

			const data = await readData(flasher, { space, address: chip.address, size });
			writeFileSync(join(dir, `chip${index}-${name}.bin`), data);
			console.error(`chip ${index} ${name}: ${size} bytes, MD5 ${getMd5(data)}`);
		}
		writeFileSync(join(dir, `chip${index}-cfi.hex`), formatCfiDump(await flasher.dumpCfi(chip.address)) + "\n");
	}
}

async function restoreFlash(flasher: Flasher89, chips: Flasher89Chip[], dir: string) {
	const savedChips: Flasher89Chip[] = JSON.parse(readFileSync(join(dir, "info.json"), "utf8"));
	for (const [index, chip] of chips.entries()) {
		const saved = savedChips[index];
		const isSameChip = saved !== undefined && saved.vid == chip.vid && saved.size == chip.size &&
			saved.pid.join() == chip.pid.join();
		if (!isSameChip)
			throw new Error(`chip ${index} of the backup does not match the phone`);
	}

	for (const [index, chip] of chips.entries()) {
		for (const [name, space] of Object.entries(WRITABLE_SPACES)) {
			const file = join(dir, `chip${index}-${name}.bin`);
			if (!existsSync(file))
				continue;
			console.error(`chip ${index} ${name}:`);
			await writeData(flasher, space, chip.address, readFileSync(file));
		}
	}
}

async function patchFlash(
	flasher: Flasher89,
	chips: Flasher89Chip[],
	patch: VkpParseResult,
	isRevert: boolean,
	options: PatchOptions
) {
	const flashAddress = getFirstChip(chips).address;
	const ranges: PatchRange[] = [];
	for (const block of listPatchBlocks(chips, patch, flashAddress)) {
		const original = await readData(flasher, { space: Flasher89Space.MAIN, ...block });
		ranges.push({ address: block.address, original, data: Buffer.from(original) });
	}

	let changeCount = 0;
	let noOldCount = 0;
	let conflictCount = 0;
	for (const write of patch.writes) {
		if (isRevert && !write.pragmas.undo)
			continue;

		const old = write.old?.subarray(0, write.size);
		const expected = isRevert ? write.new : old;
		const replacement = isRevert ? old : write.new;
		if (replacement === undefined) {
			console.error(`0x${formatHex(write.addr, 8)} (line ${write.loc.line}): no old data to revert`);
			conflictCount++;
			continue;
		}

		const flashData = getFlashData(ranges, flashAddress + write.addr, write.size);
		if (flashData.equals(replacement))
			continue;
		if (expected !== undefined && !flashData.equals(expected)) {
			printMismatch(write, flashData, expected);
			conflictCount++;
			if (!options.force)
				continue;
		}
		if (expected === undefined && write.pragmas.warn_no_old_on_apply && write.pragmas.undo)
			noOldCount++;
		flashData.set(replacement);
		changeCount++;
	}

	if (noOldCount != 0)
		console.error(`${noOldCount} writes have no old data, revert cannot undo them`);
	if (conflictCount != 0 && !options.force)
		throw new Error(`${conflictCount} writes do not match the flash, nothing written (--force writes anyway)`);
	if (changeCount == 0) {
		console.error(isRevert ? "the patch is not applied" : "the patch is already applied");
		return;
	}

	const changes = ranges.flatMap((range) => listChangedRanges(chips, range));
	const changedSize = changes.reduce((size, change) => size + change.data.length, 0);
	console.error(`${changeCount} of ${patch.writes.length} writes change ${changedSize} bytes of flash blocks`);
	if (options.dryRun)
		return;

	const action: PatchAction = isRevert ? "revert" : "apply";
	const imei = await readImei(flasher, chips);
	const logDir = createPatchLog(options.in, action, changes);
	console.error(`log: ${logDir}`);
	let status: "failed" | "done" = "failed";
	try {
		for (const change of changes)
			await writeData(flasher, Flasher89Space.MAIN, change.address, change.data);
		status = "done";
	} finally {
		const info = {
			date: new Date().toISOString(),
			action,
			patch: resolve(options.in),
			imei: imei ?? null,
			cpuId: formatHex(flasher.getInfo().chipId, 8),
			blocks: changes.map((change) => ({ address: formatHex(change.address, 8), size: change.data.length })),
			status,
		};
		writeFileSync(join(logDir, "info.json"), JSON.stringify(info, null, "\t") + "\n");
	}
}
