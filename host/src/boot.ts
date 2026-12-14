import { readFileSync } from "node:fs";
import { join } from "node:path";
import { setTimeout as delay } from "node:timers/promises";

import { Preloader89, type AsyncSerialPort, type Preloader89CodeInfo } from "@sie-js/serial";

import { findDwdPhonePort, resetPhoneViaDwd } from "./dwd.ts";
import { decodeHeader, type Platform } from "./header.ts";
import { BluetoothPeer } from "./BluetoothPeer.ts";
import { forwardOutput } from "./hostCommands.ts";
import { DEFAULT_FORMAT, findUsbPort, openPort } from "./serial.ts";
import { formatHex } from "./utils.ts";

export const DWD_USB_PATH = "webusb://device?vid=058B&pid=0015";

const PRELOADER_DIR = join(import.meta.dirname, "..", "..", "boot");
const DWD_PRELOADER_NAME = "dwd-usb-preloader-apoxi-pmb8876.bin";

const USB_WAIT_INTERVAL_MS = 100;
const DWD_POLL_INTERVAL_MS = 1000;

export type BootOptions = {
	payloadPath: string;
	devicePath: string;
	platform: Platform | undefined;
	speed: number | undefined;
	writeAddress: number | undefined;
	execAddress: number | undefined;
	resetDwdPhones: boolean;
};

function resolvePayloadLayout(options: BootOptions, payload: Buffer) {
	const header = decodeHeader(payload);
	if (header === undefined) {
		if (options.platform === undefined)
			throw new Error("payload has no PMB887X header; specify --platform");
		if (options.writeAddress === undefined || options.execAddress === undefined)
			throw new Error("payload has no PMB887X header; specify --write-addr and --exec-addr");
		return {
			cpu: undefined,
			platform: options.platform,
			board: undefined,
			writeAddress: options.writeAddress,
			execAddress: options.execAddress,
		};
	}

	if (options.platform !== undefined && options.platform != header.platform)
		throw new Error("--platform does not match the PMB887X header");
	return {
		cpu: header.cpu,
		platform: header.platform,
		board: header.board,
		writeAddress: options.writeAddress ?? header.loadAddress,
		execAddress: options.execAddress ?? header.loadAddress,
	};
}

export async function boot(options: BootOptions) {
	if (options.devicePath.startsWith("webusb:")) {
		console.error(`Waiting for USB device ${options.devicePath}...`);
		await waitForUsbDevice(options.devicePath, options.resetDwdPhones);
	}

	const port = await openPort(options.devicePath, 115200, DEFAULT_FORMAT);
	try {
		const transport = process.env.BT_HOST_TRANSPORT;
		const hci = transport ? await BluetoothPeer.connectHci(transport) : undefined;
		try {
			await loadPayload(port, options);
			console.error("<------- cut here -------");
			if (await forwardOutput(port, options.devicePath, hci) == "reboot") {
				await port.update({ baudRate: 115200 });
				await loadPayload(port, options, AbortSignal.timeout(10000));
				await forwardOutput(port, options.devicePath, hci, true);
			}
		} finally {
			await hci?.close();
		}
	} finally {
		await port.close();
	}
}

export async function loadPayload(port: AsyncSerialPort, options: BootOptions, signal?: AbortSignal) {
	const payload = readFileSync(options.payloadPath);
	if (payload.length == 0)
		throw new Error("payload is empty");

	const layout = resolvePayloadLayout(options, payload);
	const address = layout.writeAddress;
	const writeAddress = formatHex(address, 8);

	await port.flush();

	console.error("Waiting for BootROM...");
	const preloader = new Preloader89(port);
	await preloader.connect({ platform: layout.platform, preloaderCode: readPreloaderCode, ...(signal && { signal }) });
	console.error(`Connected via ${describeBootLoader(preloader)}`);
	console.error(`CPU detected: ${preloader.getCpu().toUpperCase()}`);

	const detectedCpu = preloader.getCpu();
	const isCpuChecked = layout.cpu !== undefined && layout.cpu != "pmb887x" && detectedCpu != "pmb887x";
	if (isCpuChecked && detectedCpu != layout.cpu)
		throw new Error(`Payload CPU ${layout.cpu} does not match the ${detectedCpu}!`);

	if (options.speed !== undefined)
		await preloader.setSpeed(options.speed);

	console.error("Preloader ready");

	const board = layout.board === undefined ? "" : ` [${layout.board}]`;
	console.error(`Loading payload: ${options.payloadPath}${board} -> 0x${writeAddress} (${payload.length} bytes)`);
	await preloader.writeMemory(address, payload);
	await preloader.execute(layout.execAddress, address, payload);
}

export function readPreloaderCode({ platform, cpu, bootLoader }: Preloader89CodeInfo) {
	const name = bootLoader == "dwd" ? DWD_PRELOADER_NAME : `preloader-${platform}-${cpu}.bin`;
	return readFileSync(join(PRELOADER_DIR, name));
}

function describeBootLoader(preloader: Preloader89) {
	const info = preloader.getBootLoaderInfo();
	if (info === undefined)
		return "BSL";
	return `${info.name} ${info.major}.${info.minor} (0x${info.mode.toString(16).toUpperCase()})`;
}

export async function waitForUsbDevice(path: string, resetDwdPhones: boolean) {
	let resetSent = false;
	let previousPath: string | undefined;
	let nextDwdPoll = 0;
	while (!(await findUsbPort(path))) {
		if (resetDwdPhones && performance.now() >= nextDwdPoll) {
			const phone = await findDwdPhonePort();
			if (phone?.path != previousPath) {
				previousPath = phone?.path;
				resetSent = false;
			} else if (phone && !resetSent) {
				resetSent = await resetNewDwdPhone(phone);
			}
			nextDwdPoll = performance.now() + DWD_POLL_INTERVAL_MS;
		}
		await delay(USB_WAIT_INTERVAL_MS);
	}
}

async function resetNewDwdPhone(phone: { path: string, description: string }) {
	console.error(`Resetting phone via DWD: ${phone.description}`);
	try {
		await resetPhoneViaDwd(phone.path);
		return true;
	} catch (error) {
		console.error(`DWD reset failed: ${error instanceof Error ? error.message : String(error)}`);
		return false;
	}
}
