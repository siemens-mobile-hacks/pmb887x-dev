import { setTimeout as delay } from "node:timers/promises";

import { AsyncSerialPort, AtChannel } from "@sie-js/serial";

const BAUD_RATE = 115200;
const AT_READY_TIMEOUT_MS = 120_000;
const AT_PROBE_TIMEOUT_MS = 1000;
const SIM_READY_TIMEOUT_MS = 60_000;
const SIM_POLL_INTERVAL_MS = 1000;

export async function withModem(task: (at: AtChannel) => Promise<void>) {
	await withModems(async ([at]) => await task(at!));
}

export async function withModems(task: (channels: AtChannel[]) => Promise<void>) {
	const serialPaths = process.argv.slice(2);
	if (serialPaths.length == 0)
		throw new Error("usage: TEST SERIAL...");

	const ports: AsyncSerialPort[] = [];
	const channels: AtChannel[] = [];
	try {
		for (const path of serialPaths) {
			const port = new AsyncSerialPort({ path, baudRate: BAUD_RATE });
			await port.open();
			ports.push(port);
			const at = new AtChannel(port);
			at.start();
			channels.push(at);
		}
		await Promise.all(channels.map(prepareModem));
		await task(channels);
	} finally {
		for (const at of channels)
			at.stop();
		for (const port of ports)
			await port.close();
	}
}

export async function waitForSimReady(at: AtChannel) {
	const deadline = Date.now() + SIM_READY_TIMEOUT_MS;
	let state = "";
	while (Date.now() < deadline) {
		const response = await at.sendCommand("AT+CPIN?", "+CPIN:");
		state = response.lines[0] ?? response.status;
		if (state == "+CPIN: READY")
			return;
		await delay(SIM_POLL_INTERVAL_MS);
	}
	throw new Error(`SIM is not ready within ${SIM_READY_TIMEOUT_MS / 1000} s, last AT+CPIN?: ${state}`);
}

async function prepareModem(at: AtChannel) {
	await waitForAt(at);
	const verboseErrors = await at.sendCommandNoResponse("AT+CMEE=1");
	if (!verboseErrors.success)
		throw new Error(`AT+CMEE=1: ${verboseErrors.status}`);
}

async function waitForAt(at: AtChannel) {
	const deadline = Date.now() + AT_READY_TIMEOUT_MS;
	while (Date.now() < deadline) {
		if ((await at.sendCommandNoResponse("ATQ0 V1 E0", AT_PROBE_TIMEOUT_MS)).success)
			return;
	}
	throw new Error(`no AT response within ${AT_READY_TIMEOUT_MS / 1000} s`);
}
