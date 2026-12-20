import { setTimeout as delay } from "node:timers/promises";

import type { AtChannel } from "@sie-js/serial";

const MSISDN_PREFIX = "";
const MSISDN_SUBSCRIBER_DIGITS = 9;
const DIAL_TIMEOUT_MS = 60_000;
const RING_TIMEOUT_MS = 60_000;
const CONNECT_TIMEOUT_MS = 30_000;
const RELEASE_TIMEOUT_MS = 15_000;
const CALL_POLL_INTERVAL_MS = 1000;
const CLCC_STATE_ACTIVE = 0;
const CLCC_MODE_VOICE = 0;

const CALL_STATES = new Map([
	[0, "active"],
	[1, "held"],
	[2, "dialing"],
	[3, "alerting"],
	[4, "incoming"],
	[5, "waiting"],
]);

type Call = {
	state: number;
	mode: number;
	number: string;
};

export type Phone = {
	name: string;
	at: AtChannel;
	number: string;
};

export async function getPhoneNumber(at: AtChannel) {
	const response = await at.sendCommandNoPrefix("AT+CIMI");
	const imsi = response.lines[0];
	if (!response.success || imsi === undefined || !/^\d{6,15}$/.test(imsi))
		throw new Error(`AT+CIMI: ${imsi ?? response.status}`);
	return MSISDN_PREFIX + String(Number(imsi.slice(-MSISDN_SUBSCRIBER_DIGITS)));
}

async function getCalls(at: AtChannel) {
	const response = await at.sendCommand("AT+CLCC", "+CLCC:");
	if (!response.success)
		throw new Error(`AT+CLCC: ${response.status}`);
	return response.lines.map((line) => {
		const match = line.match(/^\+CLCC: \d+,\d+,(\d+),(\d+),\d+(?:,"([^"]*)")?/);
		if (match?.[1] === undefined || match[2] === undefined)
			throw new Error(`AT+CLCC: ${line}`);
		return { state: Number(match[1]), mode: Number(match[2]), number: match[3] ?? "" } satisfies Call;
	});
}

function describeCalls(calls: Call[]) {
	if (calls.length == 0)
		return "no call";
	return calls.map((call) => `${CALL_STATES.get(call.state) ?? call.state} ${call.number}`).join(", ");
}

async function isVoiceCallActive(phone: Phone) {
	const calls = await getCalls(phone.at);
	const active = calls.length == 1 && calls[0]!.state == CLCC_STATE_ACTIVE && calls[0]!.mode == CLCC_MODE_VOICE;
	return { active, description: describeCalls(calls) };
}

async function waitForActiveCall(phone: Phone) {
	const deadline = Date.now() + CONNECT_TIMEOUT_MS;
	let description = "";
	while (Date.now() < deadline) {
		const state = await isVoiceCallActive(phone);
		if (state.active)
			return;
		description = state.description;
		await delay(CALL_POLL_INTERVAL_MS);
	}
	throw new Error(`${phone.name}: no active voice call within ${CONNECT_TIMEOUT_MS / 1000} s (${description})`);
}

async function waitForRelease(phone: Phone) {
	const deadline = Date.now() + RELEASE_TIMEOUT_MS;
	let calls: Call[] = [];
	while (Date.now() < deadline) {
		calls = await getCalls(phone.at);
		if (calls.length == 0)
			return;
		await delay(CALL_POLL_INTERVAL_MS);
	}
	throw new Error(`${phone.name}: call not released within ${RELEASE_TIMEOUT_MS / 1000} s (${describeCalls(calls)})`);
}

function waitForRing(phone: Phone) {
	return new Promise<void>((resolve, reject) => {
		const timer = setTimeout(
			() => reject(new Error(`${phone.name}: no incoming call within ${RING_TIMEOUT_MS / 1000} s`)),
			RING_TIMEOUT_MS,
		);
		timer.unref();
		phone.at.addUnsolicitedHandler("+CRING", () => {
			clearTimeout(timer);
			resolve();
		});
	});
}

async function sendCommand(phone: Phone, command: string, timeout?: number) {
	const response = await phone.at.sendCommandNoResponse(command, timeout);
	if (!response.success)
		throw new Error(`${phone.name}: ${command}: ${response.status}`);
}

export async function connectCall(caller: Phone, callee: Phone) {
	await sendCommand(callee, "AT+CRC=1");
	await Promise.all([sendCommand(caller, `ATD${callee.number};`, DIAL_TIMEOUT_MS), waitForRing(callee)]);
	console.log(`${callee.name}: incoming call`);
	await sendCommand(callee, "ATA", CONNECT_TIMEOUT_MS);
	await Promise.all([waitForActiveCall(caller), waitForActiveCall(callee)]);
	console.log(`call ${caller.name} (${caller.number}) -> ${callee.name} (${callee.number}) connected`);
}

export async function releaseCall(caller: Phone, callee: Phone) {
	await sendCommand(caller, "ATH");
	await Promise.all([waitForRelease(caller), waitForRelease(callee)]);
	console.log("call released");
}

export async function superviseCall(phones: Phone[], task: () => Promise<void>) {
	let finished = false;
	const supervision = (async () => {
		while (!finished) {
			for (const phone of phones) {
				const state = await isVoiceCallActive(phone);
				if (!state.active)
					throw new Error(`${phone.name}: call dropped (${state.description})`);
			}
			await delay(CALL_POLL_INTERVAL_MS);
		}
	})();
	try {
		await Promise.race([task(), supervision]);
	} finally {
		finished = true;
		await supervision.catch(() => undefined);
	}
}
