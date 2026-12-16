import { setTimeout as delay } from "node:timers/promises";

import type { AtChannel, PPP, PppConnectionInfo } from "@sie-js/serial";

import { waitForSimReady } from "#lib/modem.ts";

const REGISTRATION_TIMEOUT_MS = 180_000;
const ATTACH_TIMEOUT_MS = 120_000;
const DIAL_TIMEOUT_MS = 120_000;
const PPP_CONNECT_TIMEOUT_MS = 60_000;
const SIGNAL_TIMEOUT_MS = 30_000;
const OPERATOR_SELECT_TIMEOUT_MS = 60_000;
const OPERATOR_STACK_START_TIMEOUT_MS = 30_000;
const REGISTRATION_POLL_INTERVAL_MS = 1000;
const PDP_CONTEXT_ID = 1;
const REGISTERED_STATES = new Set([1, 5]);
const REGISTRATION_DENIED = 3;
const COPS_MODE_AUTOMATIC = 0;
const CME_OPERATION_NOT_ALLOWED = "+CME ERROR: 3";
const CSQ_RSSI_UNKNOWN = 99;
const CSQ_RSSI_MIN_DBM = -113;
const CSQ_RSSI_STEP_DB = 2;

const REGISTRATION_STATES = new Map([
	[0, "not registered, not searching"],
	[1, "registered, home network"],
	[2, "not registered, searching"],
	[3, "registration denied"],
	[4, "unknown"],
	[5, "registered, roaming"],
]);

async function getRegistrationState(at: AtChannel, query: string, prefix: string) {
	const response = await at.sendCommand(query, prefix);
	const match = response.lines[0]?.match(/^\S+ \d+,\s*(\d+)/);
	if (!response.success || match?.[1] === undefined)
		throw new Error(`${query}: ${response.lines[0] ?? response.status}`);
	return { state: Number(match[1]), line: response.lines[0] };
}

export async function isRegistered(at: AtChannel) {
	const { state, line } = await getRegistrationState(at, "AT+CREG?", "+CREG:");
	console.log(`GSM network: ${REGISTRATION_STATES.get(state) ?? "invalid"} (${line})`);
	return REGISTERED_STATES.has(state);
}

async function waitForRegistration(at: AtChannel, query: string, prefix: string, name: string, timeout: number) {
	const deadline = Date.now() + timeout;
	let lastState: number | undefined;
	while (Date.now() < deadline) {
		const { state, line } = await getRegistrationState(at, query, prefix);
		if (state !== lastState) {
			console.log(`${name}: ${REGISTRATION_STATES.get(state) ?? "invalid"} (${line})`);
			lastState = state;
		}
		if (REGISTERED_STATES.has(state))
			return;
		if (state == REGISTRATION_DENIED)
			throw new Error(`network denied ${name}`);
		await delay(REGISTRATION_POLL_INTERVAL_MS);
	}
	throw new Error(`no ${name} within ${timeout / 1000} s`);
}

async function waitForSignal(at: AtChannel) {
	const deadline = Date.now() + SIGNAL_TIMEOUT_MS;
	while (Date.now() < deadline) {
		const response = await at.sendCommand("AT+CSQ", "+CSQ:");
		const match = response.lines[0]?.match(/^\+CSQ: (\d+),\s*(\d+)/);
		if (!response.success || match?.[1] === undefined)
			throw new Error(`AT+CSQ: ${response.lines[0] ?? response.status}`);
		const rssi = Number(match[1]);
		if (rssi != CSQ_RSSI_UNKNOWN) {
			console.log(`signal: ${CSQ_RSSI_MIN_DBM + CSQ_RSSI_STEP_DB * rssi} dBm (${response.lines[0]})`);
			return;
		}
		await delay(REGISTRATION_POLL_INTERVAL_MS);
	}
	throw new Error(`registered, but AT+CSQ reports no signal level within ${SIGNAL_TIMEOUT_MS / 1000} s`);
}

async function getOperatorMode(at: AtChannel) {
	const response = await at.sendCommand("AT+COPS?", "+COPS:");
	const match = response.lines[0]?.match(/^\+COPS: (\d+)/);
	if (!response.success || match?.[1] === undefined)
		throw new Error(`AT+COPS?: ${response.lines[0] ?? response.status}`);
	return { mode: Number(match[1]), line: response.lines[0] };
}

async function selectAutomaticOperator(at: AtChannel) {
	const deadline = Date.now() + OPERATOR_STACK_START_TIMEOUT_MS;
	let lastLine: string | undefined;
	while (Date.now() < deadline) {
		const { mode, line } = await getOperatorMode(at);
		if (mode == COPS_MODE_AUTOMATIC)
			return;
		if (line !== lastLine) {
			console.log(`operator selection: ${line}, switching to automatic`);
			lastLine = line;
		}

		const select = await at.sendCommandNoResponse(`AT+COPS=${COPS_MODE_AUTOMATIC}`, OPERATOR_SELECT_TIMEOUT_MS);
		if (select.success)
			return;
		if (select.status != CME_OPERATION_NOT_ALLOWED)
			throw new Error(`AT+COPS=${COPS_MODE_AUTOMATIC}: ${select.status}`);
		await delay(REGISTRATION_POLL_INTERVAL_MS);
	}
	throw new Error(`operator selection is not accepted within ${OPERATOR_STACK_START_TIMEOUT_MS / 1000} s`);
}

export async function registerInNetwork(at: AtChannel) {
	await waitForSimReady(at);
	await selectAutomaticOperator(at);
	await waitForRegistration(at, "AT+CREG?", "+CREG:", "registration", REGISTRATION_TIMEOUT_MS);

	const operator = await at.sendCommand("AT+COPS?", "+COPS:");
	if (!operator.success)
		throw new Error(`AT+COPS?: ${operator.status}`);
	console.log(`operator: ${operator.lines[0]}`);

	await waitForSignal(at);
}

export async function registerAndAttachGprs(at: AtChannel) {
	await registerInNetwork(at);
	const attach = await at.sendCommandNoResponse("AT+CGATT=1", ATTACH_TIMEOUT_MS);
	if (!attach.success)
		throw new Error(`AT+CGATT=1: ${attach.status}`);
	await waitForRegistration(at, "AT+CGREG?", "+CGREG:", "GPRS attach", ATTACH_TIMEOUT_MS);
}

export async function detachGprs(at: AtChannel) {
	const response = await at.sendCommandNoResponse("AT+CGATT=0", ATTACH_TIMEOUT_MS);
	if (!response.success)
		throw new Error(`AT+CGATT=0: ${response.status}`);
}

export async function withPpp(
	at: AtChannel,
	apn: string,
	task: (ppp: PPP, connection: PppConnectionInfo) => Promise<void>,
) {
	const command = `AT+CGDCONT=${PDP_CONTEXT_ID},"IP","${apn}"`;
	const context = await at.sendCommandNoResponse(command);
	if (!context.success)
		throw new Error(`${command}: ${context.status}`);

	const ppp = await at.connectPPP(`ATD*99***${PDP_CONTEXT_ID}#`, DIAL_TIMEOUT_MS);
	try {
		const connection = await ppp.connect({ timeout: PPP_CONNECT_TIMEOUT_MS });
		console.log(`PPP: APN ${apn}, address ${connection.localAddress}`);
		await task(ppp, connection);
	} finally {
		await ppp.disconnect();
		await at.exitDataMode();
	}
}
