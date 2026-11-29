import { createHash } from "node:crypto";
import { readFileSync, writeFileSync } from "node:fs";

import { Flasher89, Flasher89Space, type Flasher89WritableSpace, type IoReadWriteProgress } from "@sie-js/serial";
import { Command, InvalidArgumentError, Option } from "commander";

import { DWD_USB_PATH, readPreloaderCode, waitForUsbDevice } from "./boot.ts";
import { decodeHeader } from "./header.ts";
import { DEFAULT_FORMAT, findSerialAdapter, openPort } from "./serial.ts";
import { formatHex, parseInteger } from "./utils.ts";

const INITIAL_BAUD_RATE = 115200;
const DEFAULT_SPEED = 1625000;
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
const CFI_DUMP_LINE_WORDS = 32;
const PROGRESS_INTERVAL_MS = 1000;

type Options = {
	payload: string;
	device?: string;
	usb?: boolean;
	speed: number;
};

type Space = "main" | "efa" | "otp";

type WritableSpace = "main" | "efa";

type RangeOptions = {
	space: Space;
};

type Range = {
	space: Flasher89Space;
	address: number;
	size: number;
};

type Action = (flasher: Flasher89) => Promise<void>;

let action: Action | undefined;
const program = new Command()
	.name("flasher89")
	.description("Read and write CFI flash of a PMB887X phone.")
	.requiredOption("-p, --payload <path>", "flasher89 binary")
	.addOption(new Option("-d, --device <path>", "serial port, tcp://, unix:// or webusb:// path (default: auto)")
		.conflicts("usb"))
	.option("--usb", `use the USB DWD interface (${DWD_USB_PATH})`)
	.addOption(new Option("-s, --speed <baud>", "baud rate").argParser(parseNumber).default(DEFAULT_SPEED))
	.showHelpAfterError();
program.command("info")
	.description("print flash chips")
	.action(() => {
		action = printInfo;
	});
program.command("ping")
	.description("check that the flasher answers")
	.argument("[count]", "request count", parseNumber, 16)
	.action((count: number) => {
		action = (flasher) => pingFlasher(flasher, count);
	});
addRangeOptions(program.command("read").description("read a flash range into a file"))
	.argument("<address>", "address", parseNumber)
	.argument("<size>", "size", parseNumber)
	.argument("<file>", "output file")
	.action((address: number, size: number, file: string, options: RangeOptions) => {
		action = (flasher) => readRange(flasher, decodeRange(options, address, size), file);
	});
program.command("dump-cfi")
	.description("print the CFI dump of a flash chip in the lib/data/cfi format")
	.argument("[address]", "any address inside the chip", parseNumber, 0xA0000000)
	.action((address: number) => {
		action = (flasher) => printCfiDump(flasher, address);
	});
program.command("write")
	.description("write a file into the main flash array or the EFA")
	.addOption(new Option("--space <space>", "address space").choices(["main", "efa"]).default("main"))
	.argument("<address>", "address", parseNumber)
	.argument("<file>", "input file")
	.action((address: number, file: string, options: { space: WritableSpace }) => {
		action = (flasher) => writeFile(flasher, options.space, address, readFileSync(file));
	});
addRangeOptions(program.command("md5").description("print the MD5 of a flash range"))
	.argument("<address>", "address", parseNumber)
	.argument("<size>", "size", parseNumber)
	.action((address: number, size: number, options: RangeOptions) => {
		action = async (flasher) => {
			const range = decodeRange(options, address, size);
			console.log((await flasher.hash(range.space, range.address, range.size)).toString("hex"));
		};
	});
addRangeOptions(program.command("blank").description("check that a flash range is erased"))
	.argument("<address>", "address", parseNumber)
	.argument("<size>", "size", parseNumber)
	.action((address: number, size: number, options: RangeOptions) => {
		action = async (flasher) => {
			const range = decodeRange(options, address, size);
			console.log(await flasher.isBlank(range.space, range.address, range.size) ? "blank" : "not blank");
		};
	});
addRangeOptions(program.command("search").description("find a byte pattern in a flash range"))
	.addOption(new Option("--align <bytes>", "match address alignment").argParser(parseNumber).default(1))
	.argument("<address>", "address", parseNumber)
	.argument("<size>", "size", parseNumber)
	.argument("<pattern>", "bytes as hex, ? for any nibble, [01.] for bits, e.g. \"1E FF 2? [.1......]\"")
	.action((address: number, size: number, pattern: string, options: RangeOptions & { align: number }) => {
		action = (flasher) => searchPattern(flasher, decodeRange(options, address, size), pattern, options.align);
	});
program.parse();
const options = program.opts<Options>();

let status = 0;
try {
	if (action === undefined)
		throw new Error("no command given");

	const payload = readFileSync(options.payload);
	const header = decodeHeader(payload);
	if (header === undefined)
		throw new Error("payload has no PMB887X header");

	let devicePath = options.usb ? DWD_USB_PATH : options.device;
	if (devicePath === undefined) {
		const adapter = await findSerialAdapter();
		console.error(`Using UART adapter: ${adapter.description}`);
		devicePath = adapter.path;
	}

	const isUsb = devicePath.startsWith("webusb:");
	if (isUsb) {
		console.error(`Waiting for USB device ${devicePath}...`);
		await waitForUsbDevice(devicePath, options.usb ?? false);
	}
	const port = await openPort(devicePath, INITIAL_BAUD_RATE, DEFAULT_FORMAT);
	try {
		const flasher = new Flasher89(port);
		console.error("Waiting for BootROM...");
		await flasher.connect({
			platform: header.platform,
			preloaderCode: readPreloaderCode,
			flasherCode: () => payload,
		});
		if (!isUsb)
			await flasher.setSpeed(options.speed);
		console.error(`Flasher ready, CPU ID 0x${formatHex(flasher.getInfo().chipId, 8)}`);
		await action(flasher);
		await flasher.disconnect();
	} finally {
		await port.close();
	}
} catch (error) {
	console.error(error instanceof Error ? error.message : String(error));
	status = 1;
}
await new Promise((resolve) => process.stdout.write("", resolve));
process.exit(status);

function addRangeOptions(command: Command) {
	return command
		.addOption(new Option("--space <space>", "address space").choices(Object.keys(SPACES)).default("main"));
}

function decodeRange(options: RangeOptions, address: number, size: number): Range {
	return { space: SPACES[options.space], address, size };
}

function parseNumber(value: string) {
	const number = parseInteger(value);
	if (number === undefined)
		throw new InvalidArgumentError("Not a number.");
	return number;
}

function printProgress(verb: string, progress: IoReadWriteProgress) {
	const speed = (progress.speed / 1024).toFixed(0);
	console.error(`${verb} ${progress.cursor} / ${progress.total}, ${speed} KiB/s, ${progress.errors} errors`);
}

async function searchPattern(flasher: Flasher89, range: Range, text: string, alignment: number) {
	const { pattern, mask } = parsePattern(text);
	const { matchCount, addresses } = await flasher.search(
		range.space, range.address, range.size, pattern, mask, alignment
	);
	for (const address of addresses)
		console.log(`0x${formatHex(address, 8)}`);
	console.error(`${matchCount} matches` + (matchCount > addresses.length ? `, first ${addresses.length} shown` : ""));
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

async function printInfo(flasher: Flasher89) {
	for (const [index, chip] of (await flasher.getFlashInfo()).entries()) {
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

async function pingFlasher(flasher: Flasher89, count: number) {
	const started = performance.now();
	for (let i = 0; i < count; i++) {
		if (!(await flasher.ping()))
			throw new Error(`ping ${i} got a wrong answer`);
	}
	console.error(`${count} pings answered in ${((performance.now() - started) / 1000).toFixed(2)} s`);
}

async function printCfiDump(flasher: Flasher89, address: number) {
	const words = await flasher.dumpCfi(address);
	console.log("# From real device");
	for (let offset = 0; offset < words.length; offset += CFI_DUMP_LINE_WORDS) {
		const line = words.slice(offset, offset + CFI_DUMP_LINE_WORDS);
		console.log(line.map((word) => formatHex(word, 4)).join(" "));
	}
}

async function readRange(flasher: Flasher89, range: Range, file: string) {
	const started = performance.now();
	const { buffer } = await flasher.readFlash(range.space, range.address, range.size, {
		onProgress: (progress) => printProgress("read", progress),
		progressInterval: PROGRESS_INTERVAL_MS,
	});
	writeFileSync(file, buffer);

	const md5 = createHash("md5").update(buffer).digest("hex");
	const seconds = (performance.now() - started) / 1000;
	console.error(`read ${range.size} bytes in ${seconds.toFixed(1)} s, MD5 ${md5}`);
}

async function writeFile(flasher: Flasher89, space: WritableSpace, address: number, data: Buffer) {
	const started = performance.now();
	const result = await flasher.writeFlash(WRITABLE_SPACES[space], address, data, {
		onProgress: (progress) => printProgress("written", progress),
		progressInterval: PROGRESS_INTERVAL_MS,
	});
	const seconds = (performance.now() - started) / 1000;
	console.error(`written ${result.written} bytes in ${seconds.toFixed(1)} s, ${result.errors} errors`);
}
