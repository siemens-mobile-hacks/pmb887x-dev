import { setTimeout as delay } from "node:timers/promises";
import { promisify } from "node:util";

import { getDeviceList, InEndpoint, OutEndpoint, usb, type Device } from "usb";

const TIMEOUT_MS = 500;
const ACK = Buffer.from("K");

function endpoint(device: Device, address: number) {
	const ep = device.interface(0).endpoint(address);
	if (ep === undefined)
		throw new Error(`Missing USB test endpoint 0x${address.toString(16)}`);
	ep.timeout = TIMEOUT_MS;
	return ep;
}

async function write(device: Device, address: number, data: Buffer) {
	const ep = endpoint(device, address);
	if (!(ep instanceof OutEndpoint) || await ep.transferAsync(data) != data.length)
		throw new Error(`USB OUT ${address} failed to transfer ${data.length} bytes`);
}

export function isUsbTestDevice(vid: number, pid: number, version: number) {
	return vid == 0x058B && pid == 0x0015 && version == 0x8876;
}

export async function openUsbTest(timeoutMs: number) {
	const deadline = performance.now() + timeoutMs;
	while (performance.now() < deadline) {
		const matches = getDeviceList().filter(({ deviceDescriptor: d }) =>
			isUsbTestDevice(d.idVendor, d.idProduct, d.bcdDevice));
		if (matches.length > 1)
			throw new Error("Multiple USB test devices");
		const device = matches[0];
		if (device !== undefined) {
			device.open();
			try {
				device.timeout = TIMEOUT_MS;
				device.interface(0).claim();
				try {
					await write(device, 4, ACK);
				} catch (error) {
					await device.interface(0).releaseAsync();
					throw error;
				}
				return device;
			} catch (error) {
				device.close();
				throw error;
			}
		}
		await delay(25);
	}
	throw new Error("USB test device did not enumerate");
}

export async function readUsbTestOutput(device: Device) {
	const ep = endpoint(device, 0x83);
	if (!(ep instanceof InEndpoint))
		throw new Error("Missing USB test console");
	ep.timeout = 3000;
	return ep.transferAsync(64);
}

export async function usbTestTransfer(device: Device, argument: string) {
	if (argument == "RESET 0 0") {
		await promisify(device.reset.bind(device))();
	} else if (argument == "CLEAR_HALT 1 0") {
		const ep = endpoint(device, 0x81);
		await promisify(ep.clearHalt.bind(ep))();
	} else {
		await transferData(device, argument);
	}
	await write(device, 4, ACK);
}

async function transferData(device: Device, argument: string) {
	const match = /^(IN|OUT|STALL_IN|NAK_IN|DUPLEX) (\d+) (\d+)$/.exec(argument);
	if (!match)
		throw new Error(`Bad USB transfer: ${argument}`);
	const operation = match[1];
	const number = Number(match[2]);
	const size = Number(match[3]);
	const input = operation != "OUT";
	if (number > 10 || number == 3 || number == 4 || size > 4096)
		throw new Error(`Invalid test endpoint or size: ${argument}`);
	if (number != 0 && input != Boolean(number & 1))
		throw new Error(`Invalid endpoint direction: ${argument}`);
	if (operation == "DUPLEX" && number == 0)
		throw new Error(`Invalid duplex pair: ${argument}`);

	const data = Buffer.alloc(size);
	for (let i = 0; i < size; i++)
		data[i] = (i * 37 + (i >>> 8) + 0x53 + number) & 0xFF;

	const stall = operation == "STALL_IN";
	const timeout = operation == "NAK_IN";
	try {
		let result;
		if (number == 0) {
			const control = promisify(device.controlTransfer.bind(device));
			result = await control(input ? 0xC0 : 0x40, 0x51, 0x1234, 0x5678, input ? size : data);
		} else if (input) {
			const ep = endpoint(device, 0x80 | number);
			if (!(ep instanceof InEndpoint))
				throw new Error("Expected an IN endpoint");
			if (timeout)
				ep.timeout = 30;
			const read = ep.transferAsync(size || ep.descriptor.wMaxPacketSize);
			if (operation == "DUPLEX") {
				const reversed = Buffer.from(data).reverse();
				const [received, sent] = await Promise.allSettled([read, write(device, number + 1, reversed)]);
				if (sent.status == "rejected")
					throw sent.reason;
				if (received.status == "rejected")
					throw received.reason;
				result = received.value;
			} else {
				result = await read;
			}
		} else {
			await write(device, number, data);
		}

		if (stall || timeout)
			throw new Error(`Unexpected USB transfer success: ${argument}`);
		if (input && (!Buffer.isBuffer(result) || !result.equals(data))) {
			const length = Buffer.isBuffer(result) ? result.length : 0;
			throw new Error(`USB data mismatch: ${argument}, received ${length} bytes`);
		}
		if (!input && number == 0 && result != size)
			throw new Error(`Short control write: ${result} of ${size}`);
	} catch (error) {
		const errno = (error as usb.LibUSBException).errno;
		if (!(stall && errno == usb.LIBUSB_TRANSFER_STALL) && !(timeout && errno == usb.LIBUSB_TRANSFER_TIMED_OUT))
			throw error;
	}
}
