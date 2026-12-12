import { setTimeout as delay } from "node:timers/promises";
import { promisify } from "node:util";

import { getDeviceList, InEndpoint, OutEndpoint, usb, type Device } from "usb";

import { UsbIpClient } from "./UsbIpClient.ts";

type TestDevice = Device | UsbIpClient;
const TIMEOUT_MS = 500;
const ACK = Buffer.from("K");

function endpoint(device: Device, address: number) {
	const ep = device.interface(0).endpoint(address);
	if (ep === undefined)
		throw new Error(`Missing USB test endpoint 0x${address.toString(16)}`);
	ep.timeout = TIMEOUT_MS;
	return ep;
}

async function write(device: TestDevice, address: number, data: Buffer) {
	if (device instanceof UsbIpClient) {
		await device.transfer(address, data);
		return;
	}
	const ep = endpoint(device, address);
	if (!(ep instanceof OutEndpoint) || await ep.transferAsync(data) != data.length)
		throw new Error(`USB OUT ${address} failed to transfer ${data.length} bytes`);
}

export function isUsbTestDevice(vid: number, pid: number, version: number) {
	return vid == 0x058B && pid == 0x0015 && version == 0x8876;
}

export async function openUsbTest(timeoutMs: number) {
	if (process.env.PMB887X_USB_IP) {
		const device = await UsbIpClient.attach(process.env.PMB887X_USB_IP, timeoutMs, isUsbTestDevice);
		try {
			await write(device, 4, ACK);
			return device;
		} catch (error) {
			device.close();
			throw error;
		}
	}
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

async function read(device: TestDevice, address: number, length: number, timeout = TIMEOUT_MS) {
	if (device instanceof UsbIpClient)
		return device.transfer(address, length, timeout);
	const ep = endpoint(device, address);
	if (!(ep instanceof InEndpoint))
		throw new Error("Expected an IN endpoint");
	ep.timeout = timeout;
	const data = await ep.transferAsync(length);
	if (!data)
		throw new Error("Missing USB IN data");
	return data;
}

export async function readUsbTestOutput(device: TestDevice) {
	return read(device, 0x83, 64, 3000);
}

export async function usbTestTransfer(device: TestDevice, argument: string) {
	if (argument == "RESET 0 0") {
		if (device instanceof UsbIpClient) {
			device.close();
			return openUsbTest(3000);
		}
		await promisify(device.reset.bind(device))();
	} else if (argument == "DESCRIPTOR 0 8" || argument == "DESCRIPTOR 0 18") {
		const length = Number(argument.split(" ")[2]);
		const expected = Buffer.from("12011001000000408b051500768800000001", "hex");
		const data = device instanceof UsbIpClient
			? await device.control(0x80, 6, 0x0100, 0, length)
			: await promisify(device.controlTransfer.bind(device))(0x80, 6, 0x0100, 0, length);
		if (!Buffer.isBuffer(data) || !data.equals(expected.subarray(0, length)))
			throw new Error("Unexpected USB device descriptor");
	} else if (argument == "CLEAR_HALT 1 0") {
		if (device instanceof UsbIpClient) {
			await device.control(2, 1, 0, 0x81, Buffer.alloc(0));
		} else {
			const ep = endpoint(device, 0x81);
			await promisify(ep.clearHalt.bind(ep))();
		}
	} else {
		await transferData(device, argument);
	}
	await write(device, 4, ACK);
	return device;
}

async function transferData(device: TestDevice, argument: string) {
	const pattern = /^(IN|IN_PADDED|OUT|STALL_IN|NAK_IN|DUPLEX|DMA_IN|DMA_IN_PAUSED|DMA_OUT) (\d+) (\d+)(?: (\d+))?$/;
	const match = pattern.exec(argument);
	if (!match)
		throw new Error(`Bad USB transfer: ${argument}`);
	const operation = match[1];
	const number = Number(match[2]);
	const size = Number(match[3]);
	const offset = Number(match[4] ?? 0);
	if (match[4] !== undefined && (operation != "IN" || !number || offset + size > 4096))
		throw new Error(`Invalid USB IN offset: ${argument}`);
	const padded = operation == "IN_PADDED";
	const dmaIn = operation == "DMA_IN" || operation == "DMA_IN_PAUSED";
	const dmaOut = operation == "DMA_OUT";
	const input = operation != "OUT" && !dmaOut;
	if (padded && (number != 0 || !size || size >= 64))
		throw new Error(`Invalid padded control transfer: ${argument}`);
	if (dmaIn && (number != 3 || !size || size > 66048 || size % 64))
		throw new Error(`Invalid USB DMA IN transfer: ${argument}`);
	if (dmaOut && (number != 4 || !size || size > 66048))
		throw new Error(`Invalid USB DMA OUT transfer: ${argument}`);
	if (!dmaIn && !dmaOut && (number > 10 || number == 3 || number == 4 || size > 4096))
		throw new Error(`Invalid test endpoint or size: ${argument}`);
	if (number != 0 && input != Boolean(number & 1))
		throw new Error(`Invalid endpoint direction: ${argument}`);
	if (operation == "DUPLEX" && number == 0)
		throw new Error(`Invalid duplex pair: ${argument}`);

	const data = Buffer.alloc(padded ? 64 : size, 0xFF);
	for (let i = 0; i < size; i++) {
		const index = offset + i;
		data[i] = (index * 37 + (index >>> 8) + (index >>> 16) + 0x53 + number) & 0xFF;
	}

	const stall = operation == "STALL_IN";
	const timeout = operation == "NAK_IN";
	try {
		let result;
		if (number == 0) {
			const type = input ? 0xC0 : 0x40;
			const request = input ? data.length || 8 : data;
			if (device instanceof UsbIpClient) {
				const response = await device.control(type, 0x51, 0x1234, 0x5678, request);
				result = input ? response : size;
			} else {
				const control = promisify(device.controlTransfer.bind(device));
				result = await control(type, 0x51, 0x1234, 0x5678, request);
			}
		} else if (input) {
			if (operation == "DMA_IN_PAUSED") {
				const ready = await read(device, 0x81, 1);
				if (!ready.equals(ACK))
					throw new Error("USB DMA FIFO did not fill");
			}
			const pending = read(device, 0x80 | number, size || 64, timeout ? 30 : TIMEOUT_MS);
			if (operation == "DUPLEX") {
				const reversed = Buffer.from(data).reverse();
				const [received, sent] = await Promise.allSettled([pending, write(device, number + 1, reversed)]);
				if (sent.status == "rejected")
					throw sent.reason;
				if (received.status == "rejected")
					throw received.reason;
				result = received.value;
			} else {
				result = await pending;
			}
		} else {
			await write(device, number, data);
		}

		if (stall || timeout)
			throw new Error(`Unexpected USB transfer success: ${argument}`);
		if (input && (!Buffer.isBuffer(result) || !result.equals(data))) {
			const length = Buffer.isBuffer(result) ? result.length : 0;
			const tail = Buffer.isBuffer(result) ? result.subarray(-13).toString("hex") : "";
			throw new Error(`USB data mismatch: ${argument}, received ${length} bytes, tail=${tail}`);
		}
		if (dmaIn) {
			const status = await read(device, 0x83, 13);
			if (!status.equals(Buffer.from("55534253785634120000000000", "hex")))
				throw new Error(`Unexpected USB DMA status: ${status.toString("hex")}`);
		}
		if (!input && number == 0 && result != size)
			throw new Error(`Short control write: ${result} of ${size}`);
	} catch (error) {
		const errno = (error as usb.LibUSBException).errno;
		if (!(stall && errno == usb.LIBUSB_TRANSFER_STALL) && !(timeout && errno == usb.LIBUSB_TRANSFER_TIMED_OUT))
			throw error;
	}
}
