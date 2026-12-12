import assert from "node:assert/strict";
import { execFileSync, spawn, type ChildProcess } from "node:child_process";
import { once } from "node:events";
import { closeSync, mkdirSync, mkdtempSync, openSync, readFileSync, rmSync, writeSync } from "node:fs";
import { createConnection, createServer, type Socket } from "node:net";
import { homedir, tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { setTimeout as delay } from "node:timers/promises";
import type { UsbIpClient } from "pmb887x-bsp-host/src/UsbIpClient.ts";
import { Screen } from "./Screen.ts";
import { createCard, type Card } from "./card.ts";

export const ROOT = resolve(import.meta.dirname, "../..");
export const DUMPS = join(homedir(), "Documents/Siemens/backup/emu");
export const STUB = join(ROOT, "build/emergency-stub.bin");
const repo = resolve(ROOT, "../../..");
const keys = { Start: "f1", Back: "f2", Mark: "kp_enter", Up: "up", Down: "down", Discard: "f1", Cancel: "f2" };
type Key = keyof typeof keys;
type Mode = "Fullflash" | "SD & FFS" | "V-Klay";
export type Boot = {
	card?: Card | false;
	online?: boolean;
	noFirmware?: boolean;
	args?: string[];
	usb?: boolean;
};

async function usbAddress() {
	const server = createServer().listen(0, "127.0.0.1");
	await once(server, "listening");
	const address = server.address();
	assert(address && typeof address == "object");
	server.close();
	await once(server, "close");
	return "127.0.0.1:" + address.port;
}

export class Recovery {
	readonly work = mkdtempSync(join(tmpdir(), "recovery-"));
	readonly flash: string;
	readonly card = join(this.work, "card.img");
	readonly model: string;
	readonly #shots: string;
	readonly #log = join(this.work, "qemu.log");
	#process: ChildProcess | undefined;
	#monitor?: Socket;
	#output?: AsyncIterator<Buffer>;
	#address = "";
	#serial: string | null = null;
	#index = 0;

	private constructor(model: string, scenario: string) {
		this.model = model;
		this.flash = join(this.work, model + ".bin");
		this.#shots = join(ROOT, "build/usb-shots", model, scenario);
	}

	static async run(
		model: string,
		scenario: string,
		image: string,
		test: (phone: Recovery) => Promise<void>,
		boot: Boot
	) {
		const phone = new Recovery(model, scenario);
		try {
			await phone.#start(image, boot);
			await test(phone);
		} catch (error) {
			await phone.saveFailure();
			throw error;
		} finally {
			try {
				await phone.stop();
			} finally {
				rmSync(phone.work, { recursive: true, force: true });
			}
		}
	}

	async #start(image: string, boot: Boot) {
		execFileSync("python3", [join(ROOT, "tools/patch-bootcore.py"), image, STUB, this.flash]);
		if (boot.noFirmware) {
			const fd = openSync(this.flash, "r+");
			try {
				writeSync(fd, Buffer.alloc(4, 255), 0, 4, 0x8003c);
			} finally {
				closeSync(fd);
			}
		}
		const socket = join(this.work, "monitor.sock");
		const args = ["--device", "siemens-" + this.model.toLowerCase(), "--fullflash", this.flash, "--headless",
			"--startup", boot.online ? "ONLINE" : "EMERGENCY", "--qemu-monitor", "unix:" + socket + ",server,nowait"];
		if (boot.card !== false) {
			createCard(this.card, boot.card ?? {});
			args.push("--sdcard", this.card);
		}
		if (boot.usb) {
			this.#address = await usbAddress();
			args.push("--accessory", "usb-cable", "--usb-ip", this.#address, "--gsm-off");
			if (image == join(DUMPS, this.model + ".bin"))
				this.#serial = this.model == "EL71" ? "358941005120442" : "490154203237518";
		}
		args.push("--rw", ...(boot.args ?? []));
		const log = openSync(this.#log, "w");
		const started = Date.now();
		try {
			this.#process = spawn(join(repo, "build/pmb887x-emu"), args, { stdio: ["ignore", log, log], cwd: repo });
			await once(this.#process, "spawn");
		} finally {
			closeSync(log);
		}
		while (Date.now() - started < 30000) {
			if (this.#process.exitCode != null || this.#process.signalCode)
				throw new Error("QEMU exited during startup\n" + this.log());
			const monitor = createConnection(socket);
			try {
				await once(monitor, "connect");
				this.#monitor = monitor;
				break;
			} catch (error) {
				monitor.destroy();
				if (!["ENOENT", "ECONNREFUSED"].includes((error as NodeJS.ErrnoException).code ?? ""))
					throw error;
				await delay(150);
			}
		}
		assert(this.#monitor, "QEMU monitor unavailable");
		this.#monitor.setTimeout(30000, () => this.#monitor?.destroy(new Error("QEMU monitor timeout")));
		this.#output = this.#monitor[Symbol.asyncIterator]();
		await this.#prompt();
		if (boot.card !== false && !boot.online && !boot.card?.recovery) {
			await this.waitTitle("Emergency Recovery", 40);
			await delay(Math.max(0, started + 7000 - Date.now()));
			await this.shot("menu");
		}
	}

	log() {
		return readFileSync(this.#log, "utf8");
	}

	async #prompt() {
		let text = "";
		this.#monitor!.setTimeout(30000);
		while (!text.endsWith("(qemu) ")) {
			const chunk = await this.#output!.next();
			assert(!chunk.done, "QEMU monitor closed");
			text += chunk.value.toString();
		}
		this.#monitor!.setTimeout(0);
		return text;
	}

	async command(line: string) {
		this.#monitor!.write(line + "\n");
		return this.#prompt();
	}

	async memory(address: number, size: number) {
		const response = await this.command(`xp /${size}xb 0x${address.toString(16)}`);
		const bytes = response.slice(response.indexOf("\n") + 1).match(/0x[0-9a-f]{2}/gi) ?? [];
		assert.equal(bytes.length, size, response);
		return Buffer.from(bytes.map(Number));
	}

	async saveFailure() {
		if (this.#monitor?.writable)
			await this.shot("failed").catch(() => {});
	}

	async stop() {
		const child = this.#process;
		if (!child?.pid)
			return;
		this.#process = undefined;
		if (child.exitCode != null || child.signalCode) {
			this.#monitor?.destroy();
			throw new Error("QEMU exited unexpectedly\n" + this.log());
		}
		const exit = once(child, "exit");
		if (this.#monitor?.writable) {
			this.#monitor.end("quit\n");
		} else {
			child.kill();
		}
		const timeout = setTimeout(() => child.kill("SIGKILL"), 10000);
		try {
			const [code, signal] = await exit;
			if (code !== 0)
				throw new Error("QEMU failed " + (signal ?? code) + "\n" + this.log());
		} finally {
			clearTimeout(timeout);
			this.#monitor?.destroy();
		}
	}

	async screen() {
		const file = join(this.work, "screen.ppm");
		const output = await this.command("screendump " + file);
		assert(!output.includes("Error"), output);
		return new Screen(readFileSync(file));
	}

	async shot(name: string) {
		await this.screen();
		mkdirSync(this.#shots, { recursive: true });
		const index = String(this.#index++).padStart(2, "0");
		const path = join(this.#shots, this.model + "-" + index + "-" + name + ".png");
		execFileSync("magick", [join(this.work, "screen.ppm"), path]);
	}

	async wait(description: string, predicate: (screen: Screen) => boolean, seconds = 30) {
		const deadline = Date.now() + seconds * 1000;
		let matched = false;
		while (Date.now() < deadline) {
			const screen = await this.screen();
			const found = predicate(screen);
			if (matched && found)
				return screen;
			matched = found;
			await delay(300);
		}
		throw new Error("Timeout waiting for " + description);
	}

	waitTitle(title: string, seconds = 30) {
		return this.wait(title, screen => screen.title(title), seconds);
	}

	waitText(text: string, seconds = 30) {
		return this.wait(text, screen => screen.contains(text), seconds);
	}

	waitScreen(title: string, text: string, seconds = 30) {
		return this.wait(title + " / " + text, screen => screen.title(title) && screen.contains(text), seconds);
	}

	async press(key: Key, pause = 500) {
		await this.command("sendkey " + keys[key] + " 200");
		await delay(200 + pause);
	}

	async #highlight(item: string, prefix = false) {
		for (let i = 0; i < 40; i++) {
			for (let retry = 0; retry < 3; retry++) {
				if ((await this.screen()).selected(item, prefix))
					return;
				await delay(150);
			}
			await this.press("Down", 200);
		}
		throw new Error("Menu item missing: " + item);
	}

	async select(item: string, prefix = false) {
		await this.#highlight(item, prefix);
		await this.press("Start");
	}

	async toggle(item: string) {
		await this.#highlight(item);
		await this.press("Mark");
	}

	async softkeys(...labels: string[]) {
		const screen = await this.screen();
		for (const label of labels)
			assert(screen.softkey(label), label);
	}

	async spinner(name: string, during: () => Promise<unknown> = () => delay(230)) {
		const first = await this.screen();
		await during();
		assert(first.spinnerChanges(await this.screen()) > 100, "Spinner stopped on " + name);
		await this.shot(name);
	}

	async usb(mode: Mode, test: (device: UsbIpClient) => Promise<void>, exitKey?: "Back" | "Discard") {
		const { UsbIpClient } = await import("pmb887x-bsp-host/src/UsbIpClient.ts");
		const revision = mode == "V-Klay" ? 0x0100 : 0x0200;
		const device = await UsbIpClient.attach(this.#address, 15000,
			(vid, pid, rev) => vid == 0x1209 && pid == 1 && rev == revision);
		try {
			const descriptor = await device.control(0x80, 6, 0x0100, 0, 18);
			const values = [];
			for (const index of descriptor.subarray(14, 17)) {
				assert(index);
				const text = await device.control(0x80, 6, 0x0300 + index, 0x0409, 255);
				assert.equal(text[0], text.length);
				assert.equal(text[1], 3);
				values.push(text.toString("utf16le", 2));
			}
			const [manufacturer, product, serial] = values;
			assert.equal(manufacturer, "BenQ-Siemens");
			assert.equal(product, `${this.model} ${mode}`);
			assert(serial && /^\d{15}$/.test(serial));
			this.#serial ??= serial;
			assert(serial == this.#serial, "Unexpected USB serial");
			await this.waitTitle(mode == "V-Klay" ? "Start V-Klay via USB" : "Mount " + mode + " via USB");
			await this.softkeys("Back");
			if (mode != "V-Klay")
				await this.waitText("Eject before leaving.");
			await this.spinner(mode.split(" ")[0]!);
			await test(device);
		} finally {
			device.close();
		}
		if (exitKey || mode != "V-Klay")
			await this.press(exitKey ?? "Back");
		await this.waitTitle("Emergency Recovery");
	}
}
