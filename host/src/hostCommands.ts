import fs from "node:fs";
import { setTimeout as delay } from "node:timers/promises";
import { crc32 } from "node:zlib";

import {
	checkBluetoothRemote,
	makeBluetoothDiscoverable,
	validateAddress,
	waitBluetoothAcl,
	type BluetoothHost,
} from "./bluetooth.ts";
import { HfpPeer } from "./HfpPeer.ts";
import { PagePeer } from "./PagePeer.ts";
import { PairingPeer } from "./PairingPeer.ts";
import { TransferPeer } from "./TransferPeer.ts";
import { playHostTone } from "./hostAudio.ts";
import { I420Image } from "./I420Image.ts";
import { UsbIpClient } from "./UsbIpClient.ts";
import type { AsyncSerialPort } from "@sie-js/serial";

import {
	closeForUsbSwitch,
	DEFAULT_FORMAT,
	openCdcAcm,
	openPort,
	sendBreak,
	transmit,
	type SerialFormat,
} from "./serial.ts";
import { openUsbTest, readUsbTestOutput, usbTestTransfer } from "./usbTest.ts";
import { formatHex, parseInteger } from "./utils.ts";

const OUTPUT_TIMEOUT_MS = 1000;
const USB_RECONNECT_TIMEOUT_MS = 5000;
const USB_CABLE_TIMEOUT_MS = 65000;
const HOST_COMMAND_PREFIX = "# HOST-CMD: ";
const IMAGE_DATA_PREFIX = "# IMAGE-DATA: ";
const IMAGE_DIRECTORY = "build/images";
const EXECUTION_CONTINUED = "# ERROR: execution continued";
const EXPECTED_RESET_OBSERVATION_MS = 1000;
const EXPECTED_RESET_RELEASE = Buffer.from("R");
const XORSHIFT32_MAX_LENGTH = 1024 * 1024;
const XORSHIFT32_END = Buffer.from([0x00, 0xFF]);
const NEWLINE = 0x0A;

const SERIAL_FORMATS = new Map<string, SerialFormat>([
	["7E1", { dataBits: 7, parity: "even" }],
	["7O1", { dataBits: 7, parity: "odd" }],
	["8N1", { dataBits: 8, parity: "none" }],
	["8E1", { dataBits: 8, parity: "even" }],
	["8O1", { dataBits: 8, parity: "odd" }],
]);

type HostCommand = {
	name: string;
	argument: string;
};

type SerialExpectation = {
	port: string;
	fd: number;
	length: number;
};

type LineSettings = {
	baudRate: number;
	format: SerialFormat;
};

function decodeHostCommand(line: Buffer): HostCommand | undefined {
	const text = line.toString();
	if (!text.startsWith(HOST_COMMAND_PREFIX))
		return undefined;
	const [name = "", ...argument] = text.slice(HOST_COMMAND_PREFIX.length).split(" ");
	return { name, argument: argument.join(" ") };
}

function parseHostNumber(command: string, argument: string, minimum: number) {
	const value = parseInteger(argument);
	if (value === undefined)
		throw new Error(`HOST-CMD ${command} argument is not a number`);
	if (value < minimum)
		throw new Error(`HOST-CMD ${command} must be at least ${minimum}`);
	return value;
}

function parseHostLevelDb(command: string, argument: string) {
	if (!/^(0|-[1-9][0-9]*)$/.test(argument))
		throw new Error(`HOST-CMD ${command} level must be an integer of at most 0 dBFS`);
	return Number(argument);
}

function parseHostString(command: string, argument: string) {
	if (argument == "")
		throw new Error(`HOST-CMD ${command} has no argument`);
	const text: unknown = JSON.parse(argument);
	if (typeof text != "string")
		throw new Error(`HOST-CMD ${command} argument must be a string`);
	if (text.length == 0)
		throw new Error(`HOST-CMD ${command} argument must not be empty`);
	return Buffer.from(text);
}

function generateXorshift32(length: number, seed: number) {
	const data = Buffer.alloc(length);
	let state = seed;
	for (let offset = 0; offset < length; offset++) {
		state = (state ^ (state << 13)) >>> 0;
		state = (state ^ (state >>> 17)) >>> 0;
		state = (state ^ (state << 5)) >>> 0;
		data[offset] = state & 0xFF;
	}
	return data;
}

function generateHostXorshift32(command: string, argument: string) {
	const fields = argument.trim().split(/\s+/);
	if (fields.length != 3)
		throw new Error(`HOST-CMD ${command} requires length, seed, and CRC32`);
	const [length, seed, expectedCrc] = fields.map(parseInteger);
	if (length === undefined || seed === undefined || expectedCrc === undefined)
		throw new Error(`HOST-CMD ${command} length, seed, and CRC32 must be numbers`);
	if (length <= 0 || length > XORSHIFT32_MAX_LENGTH)
		throw new Error(`HOST-CMD ${command} length must be between 1 and ${XORSHIFT32_MAX_LENGTH}`);
	if (seed <= 0 || seed > 0xFFFFFFFF)
		throw new Error(`HOST-CMD ${command} seed must be a nonzero 32-bit value`);
	if (expectedCrc < 0 || expectedCrc > 0xFFFFFFFF)
		throw new Error(`HOST-CMD ${command} CRC32 must be a 32-bit value`);

	const data = generateXorshift32(length, seed);
	const actualCrc = crc32(data);
	if (actualCrc != expectedCrc) {
		throw new Error(`HOST-CMD ${command} CRC32 is 0x${formatHex(actualCrc, 8)}, ` +
			`expected 0x${formatHex(expectedCrc, 8)}`);
	}
	return data;
}

function readSerial(expected: SerialExpectation, buffer: Buffer, received: number) {
	const { port, fd, length } = expected;
	let count: number;
	try {
		count = fs.readSync(fd, buffer);
	} catch (error) {
		if ((error as NodeJS.ErrnoException).code == "EAGAIN")
			return 0;
		throw error;
	}
	if (!count)
		throw new Error(`Serial port ${port} closed after ${received} bytes`);
	if (received + count > length)
		throw new Error(`Serial port ${port} received more than ${length} bytes`);
	return count;
}

async function expectSerial(argument: string) {
	const [port, size = "", crc = "", extra] = argument.trim().split(/\s+/);
	const length = parseInteger(size);
	const expectedCrc = parseInteger(crc);
	if (!port || extra !== undefined || length === undefined || expectedCrc === undefined)
		throw new Error("HOST-CMD EXPECT_SERIAL requires port, length and CRC32");

	const ports = JSON.parse(process.env.PMB887X_SERIAL_FDS ?? "{}");
	const fd = ports[port];
	if (!Number.isInteger(fd))
		throw new Error(`HOST-CMD EXPECT_SERIAL port ${port} is not connected`);

	const expected = { port, fd, length };
	const buffer = Buffer.alloc(4096);
	const deadline = performance.now() + OUTPUT_TIMEOUT_MS;
	let received = 0;
	let actualCrc = 0;
	while (true) {
		const count = readSerial(expected, buffer, received);
		if (!count) {
			if (received == length)
				break;
			if (performance.now() >= deadline)
				throw new Error(`Serial port ${port} timed out after ${received} of ${length} bytes`);
			await delay(1);
			continue;
		}
		received += count;
		actualCrc = crc32(buffer.subarray(0, count), actualCrc);
	}
	if (actualCrc != expectedCrc) {
		throw new Error(`Serial port ${port} CRC32 is 0x${formatHex(actualCrc, 8)}, ` +
			`expected 0x${formatHex(expectedCrc, 8)}`);
	}
	return expected;
}

async function handleExpectedReset(port: AsyncSerialPort, format: SerialFormat, argument: string) {
	const [assertionText = "", failuresText = "", ...nameWords] = argument.split(" ");
	const name = nameWords.join(" ");
	if (name == "")
		throw new Error("HOST-CMD EXPECT_RESET requires assertion number, failure count, and name");
	const assertion = parseInteger(assertionText);
	const failures = parseInteger(failuresText);
	if (assertion === undefined || failures === undefined)
		throw new Error("HOST-CMD EXPECT_RESET assertion number and failure count must be numbers");
	if (assertion <= 0)
		throw new Error("HOST-CMD EXPECT_RESET assertion number must be positive");
	if (failures < 0 || failures >= assertion)
		throw new Error("HOST-CMD EXPECT_RESET failure count must be below the assertion number");

	await transmit(port, format, EXPECTED_RESET_RELEASE);
	const deadline = performance.now() + EXPECTED_RESET_OBSERVATION_MS;
	let continuedOutput = Buffer.alloc(0);
	while (performance.now() < deadline) {
		const data = await port.readNextChunk(AbortSignal.timeout(OUTPUT_TIMEOUT_MS));
		if (data === undefined)
			continue;
		continuedOutput = Buffer.concat([continuedOutput, data]);
		if (continuedOutput.includes(EXECUTION_CONTINUED)) {
			process.stdout.write(continuedOutput.filter((value) => value != 0));
			throw new Error("execution continued after expected reset");
		}
	}

	const status = failures == 0 ? "PASS" : "FAIL";
	process.stdout.write(`ok ${assertion} - ${name}\n1..${assertion}\n# result: ${status} (${failures} failed)\n`);
}

export async function forwardOutput(
	bootPort: AsyncSerialPort,
	path: string,
	rebooted = false
): Promise<"reboot" | undefined> {
	const usbTimeoutMs = path.startsWith("webusb:") ? USB_RECONNECT_TIMEOUT_MS : USB_CABLE_TIMEOUT_MS;
	let port = bootPort;
	let bluetooth: BluetoothHost | undefined;
	let btTransfer: TransferPeer | undefined;
	let btHfp: HfpPeer | undefined;
	let btPairing: PairingPeer | undefined;
	let btPage: PagePeer | undefined;
	let btError: Error | undefined;
	let btAbort: AbortController | undefined;
	let usbDevice: Awaited<ReturnType<typeof openUsbTest>> | undefined;
	let isCdcAcm = false;
	let format = DEFAULT_FORMAT;
	const checkedPorts = new Map<string, SerialExpectation>();
	let pending = Buffer.alloc(0);
	let stageSent = false;
	let queued: HostCommand[] | undefined;
	let saved: LineSettings | undefined;
	const tones: Promise<void>[] = [];
	let toneError: Error | undefined;
	let image: I420Image | undefined;

	function interruptBluetooth(signal: NodeJS.Signals) {
		btAbort?.abort(new Error(`Bluetooth test interrupted by ${signal}`));
	}

	function watchBluetoothInterrupts() {
		if (btAbort)
			return;
		btAbort = new AbortController();
		process.on("SIGINT", interruptBluetooth);
		process.on("SIGTERM", interruptBluetooth);
	}

	async function closeTransport() {
		if (usbDevice instanceof UsbIpClient) {
			usbDevice.close();
		} else if (usbDevice !== undefined) {
			try {
				await usbDevice.interface(0).releaseAsync();
			} finally {
				usbDevice.close();
			}
		} else if (port !== bootPort) {
			await port.close();
		}
	}

	async function configure({ baudRate, format: newFormat }: LineSettings) {
		if (newFormat.dataBits == format.dataBits && newFormat.parity == format.parity) {
			if (baudRate != port.baudRate)
				await port.update({ baudRate });
			return;
		}
		await port.close();
		port = await openPort(path, baudRate, newFormat);
		format = newFormat;
	}

	async function execute({ name, argument }: HostCommand) {
		if (usbDevice !== undefined) {
			if (name != "USB_TRANSFER")
				throw new Error(`Unexpected USB test command: ${name}`);
			usbDevice = await usbTestTransfer(usbDevice, argument);
			return;
		}
		switch (name) {
			case "BT_DISCOVERABLE":
			case "BT_LISTEN":
			case "BT_PAGE": {
				if (name == "BT_DISCOVERABLE" && argument != "")
					throw new Error("HOST-CMD BT_DISCOVERABLE takes no argument");
				if (btHfp || btPage)
					throw new Error("Bluetooth peer already active");
				watchBluetoothInterrupts();
				try {
					const host = bluetooth ??= await makeBluetoothDiscoverable();
					btAbort?.signal.throwIfAborted();
					if (name == "BT_LISTEN") {
						const [protocol, device, channel, ...extra] = argument.split(" ");
						if (protocol != "HFP" || !device || channel != "0" || extra.length)
							throw new Error("BT_LISTEN requires HFP, the phone address and channel 0");
						validateAddress(device);
						btHfp = await HfpPeer.start(host.address, device.toUpperCase());
					} else if (name == "BT_PAGE") {
						const [outcome, remote, ...extra] = argument.split(" ");
						if (extra.length || !remote || (outcome != "REJECT" && outcome != "DISCONNECT"))
							throw new Error("BT_PAGE requires REJECT or DISCONNECT and the peer address");
						validateAddress(remote);
						btPage = PagePeer.start(host.address, remote, outcome);
					}
				} catch (error) {
					btError = error instanceof Error ? error : new Error(String(error));
				}
				await transmit(port, format, btError || !bluetooth ? Buffer.alloc(6) : bluetooth.hci);
				break;
			}
			case "BT_PAIR":
			case "BT_PIN": {
				if (!bluetooth || argument)
					throw new Error(`${name} requires BT_DISCOVERABLE and no arguments`);
				let data: Buffer;
				try {
					if (name == "BT_PAIR") {
						btPairing = await PairingPeer.start(bluetooth.address);
						data = btPairing.address;
					} else if (btHfp) {
						data = await btHfp.startPairing();
					} else if (btPairing) {
						data = await btPairing.startPairing();
					} else {
						throw new Error("BT_PIN requires BT_PAIR or BT_LISTEN HFP");
					}
				} catch (error) {
					btError = error instanceof Error ? error : new Error(String(error));
					data = Buffer.alloc(6);
				}
				await transmit(port, format, data);
				break;
			}
			case "BT_SEND":
			case "BT_RECEIVE": {
				try {
					await btTransfer?.close();
					btTransfer = undefined;
					const [protocol, channelText, sizeText, countText, ...extra] = argument.split(" ");
					if (!bluetooth || extra.length || (protocol != "L2CAP" && protocol != "RFCOMM"))
						throw new Error(`${name} requires BT_DISCOVERABLE, L2CAP or RFCOMM, channel, size and count`);
					btTransfer = await TransferPeer.start(name == "BT_SEND" ? "SEND" : "RECEIVE", protocol,
						bluetooth.address, parseHostNumber(name, channelText ?? "", 1),
						parseHostNumber(name, sizeText ?? "", 1), parseHostNumber(name, countText ?? "", 1));
				} catch (error) {
					btError = error instanceof Error ? error : new Error(String(error));
				}
				await transmit(port, format, Buffer.from(btError ? "N" : "R"));
				break;
			}
			case "BT_RECEIVED":
			case "BT_HFP_AUDIO":
			case "BT_HFP_PLAY":
			case "BT_HFP_RECORD":
			case "BT_ACL":
			case "BT_REMOTE": {
				try {
					if (!bluetooth)
						throw new Error(`${name} requires BT_DISCOVERABLE`);
					if (name == "BT_RECEIVED") {
						if (!btTransfer || argument)
							throw new Error("BT_RECEIVED requires BT_RECEIVE and no arguments");
						await btTransfer.checkReceived();
					} else if (name == "BT_ACL") {
						await waitBluetoothAcl(bluetooth, argument);
					} else if (name == "BT_REMOTE") {
						await checkBluetoothRemote(bluetooth, argument);
					} else if (!btHfp) {
						throw new Error(`${name} requires BT_LISTEN HFP`);
					} else if (name == "BT_HFP_AUDIO") {
						await btHfp.checkAudio(parseHostNumber(name, argument, 1));
					} else if (name == "BT_HFP_PLAY") {
						const [frequencyText, durationText, ...extra] = argument.split(" ");
						if (extra.length)
							throw new Error(`${name} requires frequency and duration`);
						await btHfp.playTone(parseHostNumber(name, frequencyText ?? "", 1),
							parseHostNumber(name, durationText ?? "", 1));
					} else {
						const [frequencyText, durationText, minText, maxText, ...extra] = argument.split(" ");
						if (extra.length)
							throw new Error(`${name} requires frequency, duration and the tone level window`);
						const frequencyHz = parseHostNumber(name, frequencyText ?? "", 1);
						const { toneDbfs, rmsDbfs } = await btHfp.checkTone(frequencyHz,
							parseHostNumber(name, durationText ?? "", 1),
							parseHostLevelDb(name, minText ?? ""), parseHostLevelDb(name, maxText ?? ""));
						process.stdout.write(`# Host recorded the ${frequencyHz} Hz tone at ` +
							`${toneDbfs.toFixed(1)} dBFS, RMS ${rmsDbfs.toFixed(1)} dBFS\n`);
					}
				} catch (error) {
					btError = error instanceof Error ? error : new Error(String(error));
				}
				await transmit(port, format, Buffer.from(btError ? "N" : "K"));
				break;
			}
			case "USB_TEST":
				if (argument != "")
					throw new Error("HOST-CMD USB_TEST takes no argument");
				await closeForUsbSwitch(port, path);
				usbDevice = await openUsbTest(usbTimeoutMs);
				break;
			case "CDC_ACM": {
				if (!/^[0-9a-f]{4}:[0-9a-f]{4}$/i.test(argument))
					throw new Error("HOST-CMD CDC_ACM requires a hexadecimal VID:PID");
				const baudRate = port.baudRate;
				await closeForUsbSwitch(port, path);
				({ port, path } = await openCdcAcm(argument.toUpperCase(), baudRate, format, usbTimeoutMs));
				isCdcAcm = true;
				break;
			}
			case "BAUDRATE":
				await configure({ baudRate: parseHostNumber(name, argument, 1), format });
				break;
			case "FORMAT": {
				const newFormat = SERIAL_FORMATS.get(argument);
				if (newFormat === undefined)
					throw new Error("HOST-CMD FORMAT must be 7E1, 7O1, 8N1, 8E1, or 8O1");
				await configure({ baudRate: port.baudRate, format: newFormat });
				break;
			}
			case "DTR":
			case "RTS":
				if (argument != "0" && argument != "1")
					throw new Error(`HOST-CMD ${name} must be 0 or 1`);
				await port.setSignals({ [name.toLowerCase()]: argument == "1" });
				break;
			case "SEND":
			case "SEND_XORSHIFT32": {
				const data = name == "SEND" ? parseHostString(name, argument) : generateHostXorshift32(name, argument);
				if (isCdcAcm) {
					await port.write(data);
				} else {
					await transmit(port, format, data);
				}
				break;
			}
			case "EXPECT_SERIAL": {
				const checked = await expectSerial(argument);
				checkedPorts.set(checked.port, checked);
				break;
			}
			case "EXPECT": {
				const expected = parseHostString(name, argument);
				const actual = await port.read(expected.length, OUTPUT_TIMEOUT_MS);
				if (actual === undefined)
					throw new Error(`HOST-CMD EXPECT timed out waiting for ${JSON.stringify(expected.toString())}`);
				if (!actual.equals(expected)) {
					throw new Error(`HOST-CMD EXPECT received ${JSON.stringify(actual.toString())}, ` +
						`expected ${JSON.stringify(expected.toString())}`);
				}
				break;
			}
			case "EXPECT_XORSHIFT32": {
				const expected = generateHostXorshift32(name, argument);
				const frame = Buffer.alloc(expected.length + XORSHIFT32_END.length);
				const count = await port.readInto(frame, 0, frame.length, 2500);
				if (count != frame.length)
					throw new Error(`HOST-CMD ${name} timeout after ${count} of ${frame.length} frame bytes`);

				const actual = frame.subarray(0, expected.length);
				if (!actual.equals(expected)) {
					const mismatch = actual.findIndex((byte, i) => byte != expected[i]);
					throw new Error(`HOST-CMD ${name} mismatch at byte ${mismatch} of ${expected.length}, ` +
						`expected ${expected[mismatch]}, received ${actual[mismatch]}`);
				}
				if (!frame.subarray(expected.length).equals(XORSHIFT32_END))
					throw new Error(`HOST-CMD ${name} missing end marker at byte ${expected.length}`);
				break;
			}
			case "WAIT_SERIAL": {
				const timeout = AbortSignal.timeout(parseHostNumber(name, argument, 1));
				const marker = Buffer.from("READY\n");
				let matched = 0;
				while (matched < marker.length) {
					const byte = await port.readByte(0, timeout);
					if (byte < 0)
						throw new Error("Timed out waiting for serial output to resume");
					if (byte == "?".charCodeAt(0))
						await port.write("!");
					matched = byte == marker[matched] ? matched + 1 : Number(byte == marker[0]);
				}
				break;
			}
			case "WAIT":
				await delay(parseHostNumber(name, argument, 0));
				break;
			case "BREAK":
				await sendBreak(port, parseHostNumber(name, argument, 1));
				break;
			case "RESTORE":
				if (argument != "")
					throw new Error("HOST-CMD RESTORE takes no argument");
				if (saved === undefined)
					throw new Error("HOST-CMD RESTORE outside of a BEGIN/END block");
				await configure(saved);
				break;
			case "IMAGE_I420":
				if (image !== undefined)
					throw new Error("HOST-CMD IMAGE_I420 before the previous image is complete");
				image = I420Image.start(argument);
				break;
			case "AUDIO_PLAY":
				/* The emulator runner feeds the tone to the emulated microphone. */
				if (process.env.PMB887X_AUDIO_INPUT)
					break;
				tones.push(playHostTone(argument).catch((error: unknown) => {
					toneError ??= error instanceof Error ? error : new Error(String(error));
				}));
				break;
			/* The emulator runner checks these against the audio it recorded. */
			case "AUDIO_TONE":
			case "AUDIO_GAIN":
			case "AUDIO_CLICK":
			case "AUDIO_END":
				break;
			default:
				throw new Error(`unknown HOST-CMD: ${name}`);
		}
	}

	try {
		while (true) {
			btAbort?.signal.throwIfAborted();
			let data: Buffer | undefined;
			if (usbDevice === undefined) {
				const timeout = AbortSignal.timeout(btError ? 5000 : OUTPUT_TIMEOUT_MS);
				data = await port.readNextChunk(btAbort ? AbortSignal.any([btAbort.signal, timeout]) : timeout);
			} else {
				data = await readUsbTestOutput(usbDevice);
			}
			btAbort?.signal.throwIfAborted();
			if (data === undefined) {
				if (stageSent || rebooted)
					throw new Error("Boot stage timed out");
				if (btError)
					throw btError;
				continue;
			}

			const terminator = data.indexOf(0);
			if (terminator >= 0)
				data = data.subarray(0, terminator);

			process.stdout.write(data);
			let text = Buffer.concat([pending, data]);
			let expectedReset: string | undefined;
			for (let end = text.indexOf(NEWLINE); end >= 0; end = text.indexOf(NEWLINE)) {
				const line = text.subarray(0, end).toString();
				const command = decodeHostCommand(text.subarray(0, end));
				text = text.subarray(end + 1);
				if (image !== undefined && line.startsWith(IMAGE_DATA_PREFIX)) {
					if (image.append(line.slice(IMAGE_DATA_PREFIX.length))) {
						process.stdout.write(`# image saved: ${await image.save(IMAGE_DIRECTORY)}\n`);
						image = undefined;
					}
					continue;
				}
				if (command === undefined)
					continue;

				if (command.argument != "" && (command.name == "BEGIN" || command.name == "END"))
					throw new Error(`HOST-CMD ${command.name} takes no argument`);
				if (command.name == "BEGIN") {
					if (queued !== undefined)
						throw new Error("nested HOST-CMD BEGIN");
					queued = [];
					saved = { baudRate: port.baudRate, format };
				} else if (command.name == "END") {
					if (queued === undefined)
						throw new Error("HOST-CMD END without BEGIN");
					for (const queuedCommand of queued)
						await execute(queuedCommand);
					queued = undefined;
				} else if (command.name == "BOOT_STAGE") {
					if (stageSent || queued || command.argument || port !== bootPort || usbDevice)
						throw new Error("invalid BOOT_STAGE request");
					await transmit(port, format, Buffer.from(rebooted ? "2" : "1"));
					stageSent = true;
				} else if (command.name == "EXPECT_REBOOT") {
					if (!stageSent || rebooted || queued || command.argument || expectedReset || text.length)
						throw new Error("invalid EXPECT_REBOOT request");
					const timeout = AbortSignal.timeout(EXPECTED_RESET_OBSERVATION_MS);
					while (!timeout.aborted) {
						const extra = await port.readNextChunk(timeout);
						if (!extra)
							break;
						if (extra.some(byte => byte != 0)) {
							process.stdout.write(extra);
							throw new Error("execution continued after expected power loss");
						}
					}
					return "reboot";
				} else if (command.name == "EXPECT_RESET") {
					if (queued !== undefined)
						throw new Error("HOST-CMD EXPECT_RESET inside a BEGIN/END block");
					if (expectedReset !== undefined)
						throw new Error("repeated HOST-CMD EXPECT_RESET");
					expectedReset = command.argument;
				} else if (queued === undefined) {
					await execute(command);
				} else {
					queued.push(command);
				}
			}
			pending = text;

			if (terminator >= 0 && pending.length != 0)
				throw new Error("unexpected completion byte inside test output");
			if (terminator >= 0 && queued !== undefined)
				throw new Error("unfinished HOST-CMD block");
			if (terminator >= 0 && image !== undefined)
				throw new Error("incomplete HOST-CMD IMAGE_I420 data");
			if (terminator >= 0 && btError)
				throw btError;
			if (terminator >= 0)
				break;
			if (expectedReset !== undefined) {
				await handleExpectedReset(port, format, expectedReset);
				break;
			}
		}
		for (const expected of checkedPorts.values())
			readSerial(expected, Buffer.alloc(1), expected.length);
	} finally {
		const results = await Promise.allSettled([
			closeTransport(),
			btTransfer?.close(),
			btHfp?.close(),
			btPairing?.close(),
			btPage?.close(),
			...tones,
		]);
		results.push(...await Promise.allSettled([bluetooth?.restore?.()]));
		process.off("SIGINT", interruptBluetooth);
		process.off("SIGTERM", interruptBluetooth);
		for (const result of results) {
			if (result.status == "rejected")
				throw result.reason;
		}
		if (toneError)
			throw toneError;
		btAbort?.signal.throwIfAborted();
	}
}
