import { spawn, type ChildProcessWithoutNullStreams } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";

const COMMAND_TIMEOUT_MS = 5000;
const PAIRING_TIMEOUT_MS = 15000;
const DEVICE_TIMEOUT_MS = 3000;
const ESCAPES = /\x1b\[[0-9;?]*[A-Za-z]|[\x01\x02]/g;

export class BluetoothCtl {
	#child: ChildProcessWithoutNullStreams;
	#output = "";
	#closed: Promise<void>;

	private constructor() {
		this.#child = spawn("bluetoothctl", ["--agent", "KeyboardOnly"], { env: { ...process.env, LC_ALL: "C" } });
		this.#child.stdout.setEncoding("utf8").on("data", (text: string) => this.#output += text.replace(ESCAPES, ""));
		this.#child.stderr.setEncoding("utf8").on("data", (text: string) => this.#output += text);
		this.#closed = new Promise(resolve => this.#child.once("close", () => resolve()));
	}

	static async start(adapter: string) {
		const ctl = new BluetoothCtl();
		try {
			ctl.#child.stdin.write(`select ${adapter}\n`);
			await ctl.#execute("default-agent", /Default agent request successful/);
			return ctl;
		} catch (error) {
			await ctl.close();
			throw error;
		}
	}

	/* BlueZ creates the device object shortly after the peer's ACL link comes up. */
	async trust(device: string) {
		const deadline = Date.now() + DEVICE_TIMEOUT_MS;
		while (true) {
			try {
				await this.#execute(`trust ${device}`, new RegExp(`Changing ${device} trust succeeded`, "i"));
				return;
			} catch (error) {
				if (!String(error).includes("not available") || Date.now() >= deadline)
					throw error;
			}
			await delay(200);
		}
	}

	async pair(device: string, pin: string) {
		const mark = this.#output.length;
		this.#child.stdin.write(`pair ${device}\n`);
		await this.#wait(mark, /Enter PIN code:/, PAIRING_TIMEOUT_MS);
		this.#child.stdin.write(`${pin}\n`);
		await this.#wait(mark, /Pairing successful/, PAIRING_TIMEOUT_MS);
	}

	/* Returns the properties up to Connected (Paired, Bonded and Trusted come first), or undefined for an unknown device. */
	async info(device: string) {
		const mark = this.#output.length;
		this.#child.stdin.write(`info ${device}\n`);
		const deadline = Date.now() + COMMAND_TIMEOUT_MS;
		while (Date.now() < deadline) {
			const text = this.#output.slice(mark);
			if (text.includes("not available"))
				return undefined;
			if (/Connected: (yes|no)/.test(text))
				return text;
			await delay(50);
		}
		throw new Error(`bluetoothctl info ${device} timed out`);
	}

	async remove(device: string) {
		try {
			await this.#execute(`remove ${device}`, /Device has been removed/);
		} catch (error) {
			if (!String(error).includes("not available"))
				throw error;
		}
	}

	async close() {
		this.#child.stdin.end("quit\n");
		await Promise.race([this.#closed, delay(COMMAND_TIMEOUT_MS)]);
		this.#child.kill();
		await this.#closed;
	}

	async #execute(command: string, done: RegExp) {
		const mark = this.#output.length;
		this.#child.stdin.write(`${command}\n`);
		await this.#wait(mark, done, COMMAND_TIMEOUT_MS);
	}

	async #wait(mark: number, done: RegExp, timeoutMs: number) {
		const deadline = Date.now() + timeoutMs;
		while (true) {
			const text = this.#output.slice(mark);
			if (done.test(text))
				return;
			if (/Failed|not available|org\.bluez\.Error/.test(text) || this.#child.exitCode != null)
				throw new Error(`bluetoothctl: ${text.trim()}`);
			if (Date.now() >= deadline)
				throw new Error(`bluetoothctl timed out waiting for ${done.source}: ${text.trim()}`);
			await delay(50);
		}
	}
}
