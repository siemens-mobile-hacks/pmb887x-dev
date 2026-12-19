import { randomInt } from "node:crypto";
import { execFile, spawn } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";
import { promisify } from "node:util";

import { measureTone } from "./audioTone.ts";
import { checkBlueZHost } from "./bluetooth.ts";
import { BluetoothCtl } from "./BluetoothCtl.ts";

const run = promisify(execFile);

const SCO_RATE_HZ = 8000;
const NODE_TIMEOUT_MS = 5000;
const RECORD_LEAD_MS = 500;
const TONE_MIN_DBFS = -40;
const TONE_MAX_EXCESS_DB = 6;

type PipeWireObject = {
	type: string;
	info?: { props?: Record<string, unknown> };
};

/* The PC is the HFP Audio Gateway through BlueZ and PipeWire; the phone connects to it as a Hands-Free unit. */
export class HfpPeer {
	#ctl: BluetoothCtl;
	#device: string;
	#pairing: Promise<void> | undefined;

	private constructor(ctl: BluetoothCtl, device: string) {
		this.#ctl = ctl;
		this.#device = device;
	}

	static async start(adapter: string, device: string) {
		checkBlueZHost();
		return new HfpPeer(await BluetoothCtl.start(adapter), device);
	}

	async startPairing() {
		if (this.#pairing)
			throw new Error("BT_PIN repeated");
		const pin = String(randomInt(100000, 1000000));
		await this.#ctl.trust(this.#device);
		this.#pairing = this.#ctl.pair(this.#device, pin);
		this.#pairing.catch(() => undefined);
		return Buffer.from(pin);
	}

	async checkAudio(durationMs: number) {
		await this.#pairing;
		await recordNode(await this.#findSourceNode(), durationMs);
	}

	async checkTone(frequencyHz: number, durationMs: number) {
		await this.#pairing;
		const node = await this.#findSourceNode();
		const samples = await recordNode(node, RECORD_LEAD_MS + durationMs);
		const tail = samples.subarray(samples.length - SCO_RATE_HZ * durationMs / 1000);
		const { toneDbfs, rmsDbfs } = measureTone(tail, SCO_RATE_HZ, frequencyHz);
		if (toneDbfs < TONE_MIN_DBFS || rmsDbfs - toneDbfs > TONE_MAX_EXCESS_DB) {
			throw new Error(`Headset audio has no ${frequencyHz} Hz tone: ` +
				`tone ${toneDbfs.toFixed(1)} dBFS, RMS ${rmsDbfs.toFixed(1)} dBFS`);
		}
	}

	async close() {
		try {
			await this.#pairing?.catch(() => undefined);
			await this.#ctl.remove(this.#device);
		} finally {
			await this.#ctl.close();
		}
	}

	async #findSourceNode() {
		const deadline = Date.now() + NODE_TIMEOUT_MS;
		while (true) {
			const { stdout } = await run("pw-dump", [], { timeout: 2000, maxBuffer: 64 << 20 });
			const nodes = (JSON.parse(stdout) as PipeWireObject[])
				.filter(({ type }) => type == "PipeWire:Interface:Node")
				.map(({ info }) => info?.props ?? {});
			const transport = nodes.find(props =>
				String(props["api.bluez5.address"] ?? "").toUpperCase() == this.#device);
			const source = nodes.find(props => transport && props["device.id"] == transport["device.id"] &&
				props["media.class"] == "Audio/Source");
			const name = source?.["node.name"];
			if (typeof name == "string")
				return name;
			if (Date.now() >= deadline)
				throw new Error(`PipeWire has no headset source for ${this.#device}`);
			await delay(200);
		}
	}
}

async function recordNode(node: string, durationMs: number) {
	const child = spawn("pw-record", [
		"--target", node, "--rate", String(SCO_RATE_HZ), "--channels", "1", "--format", "s16", "--raw", "-",
	]);
	const chunks: Buffer[] = [];
	let error = "";
	child.stdout.on("data", (chunk: Buffer) => chunks.push(chunk));
	child.stderr.setEncoding("utf8").on("data", (text: string) => error += text);
	const closed = new Promise(resolve => child.once("close", resolve));
	await delay(durationMs);
	child.kill("SIGINT");
	await closed;
	const data = Buffer.concat(chunks);
	const samples = new Int16Array(data.buffer, data.byteOffset, data.length >> 1);
	if (samples.length < SCO_RATE_HZ * durationMs / 2000)
		throw new Error(`pw-record captured ${samples.length} samples from ${node}${error ? `: ${error.trim()}` : ""}`);
	return samples;
}
