import { randomInt } from "node:crypto";
import { execFile, spawn, type ChildProcess } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";
import { promisify } from "node:util";

import { measureTone } from "./audioTone.ts";
import { checkBlueZHost } from "./bluetooth.ts";
import { generateTone, PLAYBACK_RATE_HZ } from "./hostAudio.ts";
import { BluetoothCtl } from "./BluetoothCtl.ts";

const run = promisify(execFile);

const SCO_RATE_HZ = 8000;
const NODE_TIMEOUT_MS = 5000;
const RECORD_LEAD_MS = 500;
const TONE_MAX_EXCESS_DB = 6;
const PLAY_LEVEL_DB = -12;

type PipeWireObject = {
	type: string;
	info?: { props?: Record<string, unknown> };
};

type PipeWireNode = {
	name: string;
	id: number;
};

/* The PC is the HFP Audio Gateway through BlueZ and PipeWire; the phone connects to it as a Hands-Free unit. */
export class HfpPeer {
	#ctl: BluetoothCtl;
	#device: string;
	#pairing: Promise<void> | undefined;
	#player: ChildProcess | undefined;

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
		const node = await this.#findNode("Audio/Source");
		await setFullVolume(node);
		await recordNode(node, durationMs);
	}

	/* Starts the tone and returns; the phone measures what arrives while it plays. */
	async playTone(frequencyHz: number, durationMs: number) {
		await this.#pairing;
		await this.#stopPlayer();
		const node = await this.#findNode("Audio/Sink");
		await setFullVolume(node);
		const player = spawn("pw-play", [
			"--target", node.name, "--rate", String(PLAYBACK_RATE_HZ),
			"--channels", "1", "--format", "s16", "--raw", "-",
		], { stdio: ["pipe", "ignore", "inherit"] });
		await new Promise<void>((resolve, reject) => player.once("spawn", resolve).once("error", reject));
		/* Stopping the player before the tone ends breaks the pipe. */
		player.stdin?.on("error", () => undefined);
		player.stdin?.end(generateTone({ frequencyHz, durationMs, levelDb: PLAY_LEVEL_DB }));
		this.#player = player;
	}

	async checkTone(frequencyHz: number, durationMs: number, minDbfs: number, maxDbfs: number) {
		await this.#pairing;
		const node = await this.#findNode("Audio/Source");
		await setFullVolume(node);
		const samples = await recordNode(node, RECORD_LEAD_MS + durationMs);
		const tail = samples.subarray(samples.length - SCO_RATE_HZ * durationMs / 1000);
		const level = measureTone(tail, SCO_RATE_HZ, frequencyHz);
		const inWindow = level.toneDbfs >= minDbfs && level.toneDbfs <= maxDbfs;
		if (!inWindow || level.rmsDbfs - level.toneDbfs > TONE_MAX_EXCESS_DB) {
			throw new Error(`Headset audio has no ${frequencyHz} Hz tone between ${minDbfs} and ${maxDbfs} dBFS: ` +
				`tone ${level.toneDbfs.toFixed(1)} dBFS, RMS ${level.rmsDbfs.toFixed(1)} dBFS`);
		}
		return level;
	}

	async close() {
		try {
			await this.#stopPlayer();
			await this.#pairing?.catch(() => undefined);
			await this.#ctl.remove(this.#device);
		} finally {
			await this.#ctl.close();
		}
	}

	async #stopPlayer() {
		const player = this.#player;
		this.#player = undefined;
		if (!player || player.exitCode !== null || player.signalCode !== null)
			return;
		const closed = new Promise(resolve => player.once("close", resolve));
		player.kill();
		await closed;
	}

	/* The visible headset node of a class shares the device.id of the transport node that carries the address. */
	async #findNode(mediaClass: "Audio/Source" | "Audio/Sink") {
		const deadline = Date.now() + NODE_TIMEOUT_MS;
		while (true) {
			const { stdout } = await run("pw-dump", [], { timeout: 2000, maxBuffer: 64 << 20 });
			const nodes = (JSON.parse(stdout) as PipeWireObject[])
				.filter(({ type }) => type == "PipeWire:Interface:Node")
				.map(({ info }) => info?.props ?? {});
			const transport = nodes.find(props =>
				String(props["api.bluez5.address"] ?? "").toUpperCase() == this.#device);
			const node = nodes.find(props => transport && props["device.id"] == transport["device.id"] &&
				props["media.class"] == mediaClass);
			const name = node?.["node.name"];
			const id = node?.["object.id"];
			if (typeof name == "string" && typeof id == "number")
				return { name, id };
			if (Date.now() >= deadline)
				throw new Error(`PipeWire has no headset ${mediaClass} for ${this.#device}`);
			await delay(200);
		}
	}
}

/* A headset node keeps its own software volume, which scales the samples it carries. */
async function setFullVolume(node: PipeWireNode) {
	await run("wpctl", ["set-volume", String(node.id), "1.0"], { timeout: 2000 });
}

async function recordNode(node: PipeWireNode, durationMs: number) {
	const child = spawn("pw-record", [
		"--target", node.name, "--rate", String(SCO_RATE_HZ), "--channels", "1", "--format", "s16", "--raw", "-",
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
	if (samples.length < SCO_RATE_HZ * durationMs / 2000) {
		const detail = error ? `: ${error.trim()}` : "";
		throw new Error(`pw-record captured ${samples.length} samples from ${node.name}${detail}`);
	}
	return samples;
}
