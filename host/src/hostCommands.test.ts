import assert from "node:assert/strict";
import { test } from "node:test";

import { AsyncSerialPort, DWD } from "@sie-js/serial";
import { WebUSBBinding } from "serialport-bindings-webusb";
import { SerialPort } from "serialport-rs";

import { DWD_USB_PATH, waitForUsbDevice } from "./boot.ts";
import { findDwdPhonePort } from "./dwd.ts";

test("DWD opens only the last interface of the first matching phone", { timeout: 3000 }, async (t) => {
	const nativeDevice = { vendorId: 0x058B, productId: 0x0015, deviceVersionMajor: 1 };
	const phone = { vendorId: "04da", productId: "2129", serialNumber: "first" };
	let reset = false;
	t.mock.method(WebUSBBinding, "list", async () => reset ? [{ path: DWD_USB_PATH, nativeDevice }] : []);
	const data = { ...phone, path: "data" };
	const modem = { ...phone, path: "modem" };
	const other = { ...phone, path: "other", serialNumber: "other" };
	let scans = 0;
	t.mock.method(SerialPort, "list", async () => ++scans == 1 ? [data] : [data, modem, other]);
	const open = t.mock.method(AsyncSerialPort.prototype, "open", async () => {});
	t.mock.method(AsyncSerialPort.prototype, "close", async () => {});
	t.mock.method(DWD.prototype, "connect", async () => {});
	t.mock.method(DWD.prototype, "reset", async () => {
		assert.ok(scans > 1, "reset before the modem appeared");
		reset = true;
	});
	await waitForUsbDevice(DWD_USB_PATH, true);
	assert.equal(open.mock.callCount(), 1);
	assert.equal((await findDwdPhonePort())?.path, "modem");
});

test("DWD groups ports by location when the serial number is missing", async (t) => {
	const phone = { vendorId: "04da", productId: "2129" };
	t.mock.method(SerialPort, "list", async () => [
		{ ...phone, path: "data", locationId: "A" },
		{ ...phone, path: "modem", locationId: "A" },
		{ ...phone, path: "other", locationId: "B" },
	]);
	assert.equal((await findDwdPhonePort())?.path, "modem");
});
