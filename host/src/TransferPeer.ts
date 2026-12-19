import { spawn, type ChildProcessWithoutNullStreams } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";

import { checkBlueZHost } from "./bluetooth.ts";

const LISTEN_TIMEOUT_MS = 3000;
const RECEIVE_TIMEOUT_MS = 5000;

export type TransferDirection = "SEND" | "RECEIVE";
export type TransferProtocol = "L2CAP" | "RFCOMM";

const TOOLS: Record<TransferProtocol, { name: string; modes: Record<TransferDirection, string> }> = {
	L2CAP: { name: "l2test", modes: { SEND: "-w", RECEIVE: "-r" } },
	RFCOMM: { name: "rctest", modes: { SEND: "-w", RECEIVE: "-d" } },
};

/*
 * Data transfers through the BlueZ test tools. Both send frames of a sequence number, the frame size and 0x7F.
 * l2test -r checks received frames; rctest has no check, so only the RFCOMM byte count is verified.
 */
export class TransferPeer {
	#child: ChildProcessWithoutNullStreams;
	#protocol: TransferProtocol;
	#size: number;
	#count: number;
	#output = "";
	#closed: Promise<void>;

	private constructor(args: string[], protocol: TransferProtocol, size: number, count: number) {
		this.#protocol = protocol;
		this.#size = size;
		this.#count = count;
		this.#child = spawn(TOOLS[protocol].name, args);
		this.#child.stdout.setEncoding("utf8").on("data", (text: string) => this.#output += text);
		this.#child.stderr.setEncoding("utf8").on("data", (text: string) => this.#output += text);
		this.#closed = new Promise(resolve => this.#child.once("close", () => resolve()));
	}

	static async start(
		direction: TransferDirection,
		protocol: TransferProtocol,
		adapter: string,
		channel: number,
		size: number,
		count: number
	) {
		checkBlueZHost();
		const args = [TOOLS[protocol].modes[direction], "-i", adapter, "-P", String(channel), "-b", String(size)];
		if (direction == "SEND")
			args.push("-N", String(count));
		const peer = new TransferPeer(args, protocol, size, count);
		try {
			await peer.#waitOutput(/Waiting for connection/, LISTEN_TIMEOUT_MS);
			return peer;
		} catch (error) {
			await peer.close();
			throw error;
		}
	}

	async checkReceived() {
		const deadline = Date.now() + RECEIVE_TIMEOUT_MS;
		const expected = this.#size * this.#count;
		while (this.#receivedBytes() < expected) {
			if (Date.now() >= deadline)
				throw new Error(`Host received ${this.#receivedBytes()} of ${expected} bytes: ${this.#output.trim()}`);
			await delay(50);
		}
		if (this.#receivedBytes() != expected || /mismatch/.test(this.#output))
			throw new Error(`Host received unexpected data: ${this.#output.trim()}`);
	}

	async close() {
		this.#child.kill();
		await this.#closed;
		if (/failed|Can't/i.test(this.#output))
			throw new Error(`Bluetooth transfer failed: ${this.#output.trim()}`);
	}

	/* l2test reports each frame of -b bytes as "N bytes in ..."; rctest -d reports each read as "Received N bytes". */
	#receivedBytes() {
		const pattern = this.#protocol == "L2CAP" ? /(\d+) bytes in / : /Received (\d+) bytes/;
		let total = 0;
		for (const match of this.#output.matchAll(new RegExp(pattern, "g")))
			total += Number(match[1]);
		return total;
	}

	async #waitOutput(pattern: RegExp, timeoutMs: number) {
		const deadline = Date.now() + timeoutMs;
		while (!pattern.test(this.#output)) {
			if (Date.now() >= deadline || this.#child.exitCode != null)
				throw new Error(`Bluetooth transfer tool did not start: ${this.#output.trim()}`);
			await delay(20);
		}
	}
}
