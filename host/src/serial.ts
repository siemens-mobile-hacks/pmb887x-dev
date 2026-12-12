import { readlink } from "node:fs/promises";
import { setTimeout as delay } from "node:timers/promises";

import { AsyncSerialPort } from "@sie-js/serial";
import { SocketBinding } from "serialport-bindings-socket";
import { WebUSBBinding } from "serialport-bindings-webusb";
import { SerialPort } from "serialport-rs";

import { isUsbTestDevice } from "./usbTest.ts";

const START_BITS = 1;
const STOP_BITS = 1;
const IDLE_SIGNALS = { dtr: false, rts: false, brk: false };

const SERIAL_ADAPTERS = new Map([
	["1A86:5523", "QinHeng CH341"],
	["1A86:7522", "QinHeng CH340"],
	["1A86:7523", "QinHeng CH340"],
	["1A86:7584", "QinHeng CH340S"],
	["0403:6001", "FTDI FT232"],
	["0403:6010", "FTDI FT2232"],
	["0403:6011", "FTDI FT4232"],
	["0403:6014", "FTDI FT232H"],
	["0403:6015", "FTDI bridge"],
	["10C4:EA60", "Silicon Labs CP210x"],
	["10C4:EA61", "Silicon Labs CP210x"],
	["10C4:EA63", "Silicon Labs CP210x"],
	["10C4:EA70", "Silicon Labs CP2105"],
	["10C4:EA71", "Silicon Labs CP2108"],
	["067B:2303", "Prolific PL2303"],
]);

export type SerialFormat = {
	dataBits: 7 | 8;
	parity: "none" | "even" | "odd";
};

export const DEFAULT_FORMAT: SerialFormat = { dataBits: 8, parity: "none" };

export async function findSerialAdapter() {
	const adapters = [];
	for (const port of await SerialPort.list()) {
		const usbId = `${port.vendorId ?? ""}:${port.productId ?? ""}`.toUpperCase();
		const name = SERIAL_ADAPTERS.get(usbId);
		if (name !== undefined)
			adapters.push({ path: port.path, description: `${port.path} (${usbId}, ${name})` });
	}

	const [adapter, ...others] = adapters;
	if (adapter === undefined)
		throw new Error("no UART adapter found; specify --device");
	if (others.length != 0) {
		const lines = adapters.map(({ description }) => `\t${description}`);
		throw new Error(["multiple UART adapters found; specify --device:", ...lines].join("\n"));
	}
	return adapter;
}

export async function openCdcAcm(usbId: string, baudRate: number, format: SerialFormat, timeoutMs: number) {
	const virtualPort = process.env.PMB887X_USB_SERIAL;
	if (virtualPort)
		return { port: await openPort(virtualPort, baudRate, format), path: virtualPort };

	const link = process.env.PMB887X_USB_TTY_LINK;
	const deadline = performance.now() + timeoutMs;
	let lastError: unknown;
	while (performance.now() < deadline) {
		let path: string | undefined;
		if (link) {
			try {
				path = await readlink(link);
			} catch (error) {
				lastError = error;
				await delay(50);
				continue;
			}
		}
		for (const binding of path ? [SerialPort] : [WebUSBBinding, SerialPort]) {
			const matches = (await binding.list()).filter(port =>
				(!path || path == port.path) && `${port.vendorId}:${port.productId}`.toUpperCase() == usbId);
			if (matches.length > 1)
				throw new Error(`Multiple CDC ACM ports found for ${usbId}`);
			const device = matches[0];
			if (!device)
				continue;
			try {
				const port = await openPort(device.path, baudRate, format);
				return { port, path: device.path };
			} catch (error) {
				lastError = error;
			}
		}
		await delay(50);
	}
	throw new Error(`Timed out opening CDC ACM ${usbId}` + (lastError ? `: ${lastError}` : ""));
}

export async function findUsbPort(path: string) {
	const selector = new URL(path);
	if (selector.host != "device" || !selector.searchParams.has("vid") || !selector.searchParams.has("pid"))
		throw new Error(`Invalid WebUSB serial port: ${path}`);

	return (await WebUSBBinding.list()).find(({ path, nativeDevice: device }) => {
		const params = new URL(path).searchParams;
		for (const [name, value] of selector.searchParams) {
			const actual = params.get(name);
			if (name == "vid" || name == "pid") {
				if (actual?.toUpperCase() != value.toUpperCase())
					return false;
			} else if (actual != value) {
				return false;
			}
		}
		const version = (device.deviceVersionMajor << 8) |
			(device.deviceVersionMinor << 4) | device.deviceVersionSubminor;
		return !isUsbTestDevice(device.vendorId, device.productId, version);
	});
}

export async function openPort(path: string, baudRate: number, format: SerialFormat) {
	const options = { path, baudRate, ...format };
	let port;
	if (/^(tcp|unix)[a-z-]*:/.test(path)) {
		port = new AsyncSerialPort({ ...options, binding: SocketBinding });
	} else if (path.startsWith("webusb:")) {
		const device = await findUsbPort(path);
		if (!device)
			throw new Error(`USB serial port disappeared: ${path}`);
		port = new AsyncSerialPort({
			...options,
			binding: WebUSBBinding,
			usbDevice: device.nativeDevice,
			usbInterfaceNumber: device.interfaceNumber,
			hupcl: false,
		});
	} else {
		port = new AsyncSerialPort({ ...options, hupcl: false });
	}
	await port.open();
	try {
		await port.setSignals(IDLE_SIGNALS);
		return port;
	} catch (error) {
		await port.close();
		throw error;
	}
}

export async function closeForUsbSwitch(port: AsyncSerialPort, path: string) {
	try {
		await port.close();
	} catch (error) {
		const connected = path.startsWith("webusb:")
			? await findUsbPort(path)
			: (await SerialPort.list()).some(device => device.path == path);
		if (connected)
			throw error;
	}
}

export async function transmit(port: AsyncSerialPort, format: SerialFormat, data: Buffer) {
	const started = performance.now();
	await port.write(data);
	await port.drain();

	const parityBits = format.parity == "none" ? 0 : 1;
	const frameBits = START_BITS + format.dataBits + parityBits + STOP_BITS;
	const remainingMs = data.length * frameBits * 1000 / port.baudRate - (performance.now() - started);
	if (remainingMs > 0)
		await delay(remainingMs);
}

export async function sendBreak(port: AsyncSerialPort, durationMs: number) {
	await port.setSignals({ ...IDLE_SIGNALS, brk: true });
	await delay(durationMs);
	await port.setSignals(IDLE_SIGNALS);
}
