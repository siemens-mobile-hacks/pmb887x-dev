import assert from "node:assert/strict";
import fs from "node:fs";
import { test } from "node:test";

import { AsyncSerialPort, DWD } from "@sie-js/serial";
import { WebUSBBinding } from "serialport-bindings-webusb";
import { SerialPort } from "serialport-rs";

import { DWD_USB_PATH, waitForUsbDevice } from "./boot.ts";
import { findDwdPhonePort } from "./dwd.ts";
import { forwardOutput } from "./hostCommands.ts";
import { closeForUsbSwitch, DEFAULT_FORMAT, findUsbPort, openCdcAcm, openPort } from "./serial.ts";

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

test("CDC_ACM opens the WebUSB port selected by VID and PID", async (t) => {
	const path = "webusb://device?vid=1209&pid=0001";
	const nativeDevice = { vendorId: 0x1209, productId: 1 };
	t.mock.method(WebUSBBinding, "list", async () => [{ path, vendorId: "1209", productId: "0001", nativeDevice }]);
	t.mock.method(SerialPort, "list", async () => assert.fail("unexpected native port lookup"));
	const close = t.mock.fn(async () => {});
	const open = t.mock.method(WebUSBBinding, "open", async () => ({
		isOpen: true,
		read: () => new Promise<never>(() => {}),
		set: async () => {},
		close,
	}));
	const selected = await openCdcAcm("1209:0001", 115200, DEFAULT_FORMAT, 1000);
	await selected.port.close();
	assert.equal(open.mock.calls[0]?.arguments[0]?.path, path);
	assert.equal(close.mock.callCount(), 1);
});

test("DWD discovery ignores the USB test interface during reboot", async (t) => {
	const nativeDevice = {
		vendorId: 0x058B,
		productId: 0x0015,
		deviceVersionMajor: 0x88,
		deviceVersionMinor: 7,
		deviceVersionSubminor: 6,
	};
	const ports = [{ path: DWD_USB_PATH, nativeDevice, interfaceNumber: 0 }];
	t.mock.method(WebUSBBinding, "list", async () => ports);
	assert.equal(await findUsbPort(DWD_USB_PATH), undefined);
	const bootRom = { ...nativeDevice, deviceVersionMajor: 1 };
	ports.push({ path: DWD_USB_PATH + "&instance=1", nativeDevice: bootRom, interfaceNumber: 0 });
	const open = t.mock.method(WebUSBBinding, "open", async () => ({
		isOpen: true,
		read: () => new Promise<never>(() => {}),
		set: async () => {},
		close: async () => {},
	}));
	const port = await openPort(DWD_USB_PATH, 115200, DEFAULT_FORMAT);
	await port.close();
	assert.equal(open.mock.calls[0]?.arguments[0]?.usbDevice, bootRom);
});

test("A USB switch only tolerates close errors after the boot device disappears", async (t) => {
	const port = new AsyncSerialPort({ path: DWD_USB_PATH, baudRate: 115200 });
	t.mock.method(port, "close", async () => {
		throw new Error("USB close failed");
	});
	const nativeDevice = { vendorId: 0x058B, productId: 0x0015, deviceVersionMajor: 1 };
	const ports = [{ path: DWD_USB_PATH, nativeDevice }];
	t.mock.method(WebUSBBinding, "list", async () => ports);
	await assert.rejects(closeForUsbSwitch(port, DWD_USB_PATH), /USB close failed/);
	ports.pop();
	await closeForUsbSwitch(port, DWD_USB_PATH);
});

test("CDC_ACM continues the command block when the boot TTY disappears", async (t) => {
	const path = "boot-tty";
	const boot = new AsyncSerialPort({ path, baudRate: 115200 });
	const commands = [
		"# HOST-CMD: BEGIN\n# HOST-CMD: CDC_ACM 1209:",
		"00AB\n# HOST-CMD: SEND \"!\"\n# HOST-CMD: END\n",
	];
	t.mock.method(boot, "readNextChunk", async () => {
		const chunk = commands.shift();
		assert.ok(chunk, "read from disconnected boot port");
		return Buffer.from(chunk);
	});
	t.mock.method(boot, "close", async () => {
		throw new Error("Serial device disconnected");
	});
	t.mock.method(boot, "write", async () => assert.fail("write to disconnected boot port"));

	t.mock.method(WebUSBBinding, "list", async () => []);
	let now = 0;
	t.mock.method(performance, "now", () => now);
	let scans = 0;
	t.mock.method(SerialPort, "list", async () => {
		now += 6000;
		const ports = [{ path: "other-tty", vendorId: "1209", productId: "00ac" }];
		if (++scans > 2)
			ports.push({ path: "cdc-tty", vendorId: "1209", productId: "00ab" });
		return ports;
	});
	const serial = AsyncSerialPort.prototype;
	t.mock.method(serial, "open", async () => {});
	t.mock.method(serial, "setSignals", async () => {});
	const write = t.mock.method(serial, "write", async () => {});
	t.mock.method(serial, "readNextChunk", async () => Buffer.from("ok 1 - switched\n\0"));
	const close = t.mock.method(serial, "close", async () => {});

	await forwardOutput(boot, path);
	assert.ok(scans > 2, "the first CDC scan only found a different PID");
	assert.deepEqual(write.mock.calls.map((call) => call.arguments), [[Buffer.from("!")]]);
	assert.equal(close.mock.callCount(), 1);
});

test("WAIT_SERIAL ignores cable noise and resumes TAP after the phone reconnects", async (t) => {
	const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
	const chunks = [
		"# HOST-CMD: BEGIN\n# HOST-CMD: WAIT_SERIAL 1000\n# HOST-CMD: END\n",
		"# HOST-CMD: BEGIN\n# HOST-CMD: SEND \"K\"\n# HOST-CMD: END\n\0",
	];
	const bytes = [0x3F, 0, 0xFF, ...Buffer.from("RE\0?READY\n")];
	t.mock.method(port, "readNextChunk", async () => Buffer.from(chunks.shift()!));
	t.mock.method(port, "readByte", async () => bytes.shift() ?? -1);
	const write = t.mock.method(port, "write", async () => {});
	t.mock.method(port, "drain", async () => {});

	await forwardOutput(port, "test");
	assert.deepEqual(write.mock.calls.map(call => call.arguments), [["!"], ["!"], [Buffer.from("K")]]);
});

test("WAIT_SERIAL rejects a partial marker on timeout", async (t) => {
	const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
	const bytes = [...Buffer.from("READ")];
	t.mock.method(port, "readNextChunk", async () =>
		Buffer.from("# HOST-CMD: BEGIN\n# HOST-CMD: WAIT_SERIAL 1000\n# HOST-CMD: END\n"));
	t.mock.method(port, "readByte", async () => bytes.shift() ?? -1);

	await assert.rejects(forwardOutput(port, "test"), /Timed out waiting for serial output/);
});

for (const { name, bytes, error } of [
	{ name: "exact frame", bytes: "a5a3c49800ff" },
	{ name: "extra byte", bytes: "a5a3c4984100ff", error: /end marker/ },
	{ name: "extra zero", bytes: "a5a3c4980000ff", error: /end marker/ },
	{ name: "missing marker", bytes: "a5a3c498", error: /timeout/ },
	{ name: "corrupt tail", bytes: "a5a3c49900ff", error: /mismatch at byte 3/ },
]) {
	test(`EXPECT_XORSHIFT32 acknowledgement with ${name}`, async (t) => {
		const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
		const commands = [
			"# HOST-CMD: BEGIN\n# HOST-CMD: EXPECT_XORSHIFT32 4 0x12345678 0xD18DDC2E\n",
			"# HOST-CMD: SEND \"K\"\n# HOST-CMD: END\n",
			"ok 1 - received\n\0",
		];
		t.mock.method(port, "readNextChunk", async () => Buffer.from(commands.shift()!));
		t.mock.method(port, "readInto", async (buffer: Buffer, offset = 0, length = buffer.length) =>
			Buffer.from(bytes, "hex").copy(buffer, offset, 0, length));
		const write = t.mock.method(port, "write", async () => {});
		t.mock.method(port, "drain", async () => {});

		if (error) {
			await assert.rejects(forwardOutput(port, "test"), error);
			assert.equal(write.mock.callCount(), 0);
		} else {
			await forwardOutput(port, "test");
			assert.deepEqual(write.mock.calls.map((call) => call.arguments), [[Buffer.from("K")]]);
		}
	});
}

for (const { name, chunks, leak, error } of [
	{ name: "fragmented stream", chunks: ["123", "456789"] },
	{ name: "corrupt stream", chunks: ["123456788"], error: /CRC32/ },
	{ name: "trailing byte", chunks: ["123456789", "!"], error: /more than 9 bytes/ },
	{ name: "loopback leak", chunks: ["123456789"], leak: ["!"], error: /more than 0 bytes/ },
	{ name: "late trailing byte", chunks: ["123456789", "", "!"], error: /more than 9 bytes/ },
	{ name: "late loopback leak", chunks: ["123456789"], leak: ["", "!"], error: /more than 0 bytes/ },
]) {
	test(`EXPECT_SERIAL checks ${name}`, async (t) => {
		const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
		const commands = [
			"# HOST-CMD: BEGIN",
			"# HOST-CMD: EXPECT_SERIAL USIF 9 0xCBF43926",
			"# HOST-CMD: EXPECT_SERIAL USART1 0 0",
			"# HOST-CMD: END",
			"\0",
		];
		t.mock.method(port, "readNextChunk", async () => Buffer.from(commands.join("\n")));
		const saved = process.env.PMB887X_SERIAL_FDS;
		process.env.PMB887X_SERIAL_FDS = JSON.stringify({ USIF: 23, USART1: 17 });
		t.after(() => {
			if (saved === undefined) {
				delete process.env.PMB887X_SERIAL_FDS;
			} else {
				process.env.PMB887X_SERIAL_FDS = saved;
			}
		});
		t.mock.method(fs, "readSync", (fd: number, buffer: Buffer) => {
			const data = fd == 23 ? chunks.shift() : leak?.shift();
			if (!data)
				throw Object.assign(new Error(), { code: "EAGAIN" });
			return buffer.write(data);
		});
		if (error) {
			await assert.rejects(forwardOutput(port, "test"), error);
		} else {
			await forwardOutput(port, "test");
		}
	});
}

test("EXPECT_REBOOT requires a second boot and distinguishes stages", async (t) => {
	const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
	const chunks = ["# HOST-CMD: BOOT_STAGE\n", "# HOST-CMD: EXPECT_REBOOT\n", "\0"];
	t.mock.method(port, "readNextChunk", async () => chunks.length ? Buffer.from(chunks.shift()!) : undefined);
	const write = t.mock.method(port, "write", async () => {});
	t.mock.method(port, "drain", async () => {});

	assert.equal(await forwardOutput(port, "test"), "reboot");
	chunks.push("# HOST-CMD: BOOT_STAGE\n", "ok 1 - reason\n\0");
	assert.equal(await forwardOutput(port, "test", undefined, true), undefined);
	assert.deepEqual(write.mock.calls.map(call => call.arguments), [[Buffer.from("1")], [Buffer.from("2")]]);
});

test("EXPECT_REBOOT rejects continued execution even after a stray zero", async (t) => {
	const port = new AsyncSerialPort({ path: "test", baudRate: 115200 });
	const chunks = ["# HOST-CMD: BOOT_STAGE\n", "# HOST-CMD: EXPECT_REBOOT\n", "\0", "# ERROR: execution continued"];
	t.mock.method(port, "readNextChunk", async () => Buffer.from(chunks.shift()!));
	t.mock.method(port, "write", async () => {});
	t.mock.method(port, "drain", async () => {});
	await assert.rejects(forwardOutput(port, "test"), /execution continued/);
});
