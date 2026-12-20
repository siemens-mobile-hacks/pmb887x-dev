import { setTimeout as delay } from "node:timers/promises";

import { connectCall, getPhoneNumber, releaseCall, superviseCall, type Phone } from "#lib/call.ts";
import { registerInNetwork } from "#lib/gprs.ts";
import { withModems } from "#lib/modem.ts";
import { appendSamples, compareSpeech, getFileSize, readWav, type Wav } from "#lib/speech.ts";

const SETTLE_MS = 1000;
const MICROPHONE_CHUNK_MS = 20;
const RECORD_MARGIN_MS = 3000;
const MIN_BAND_CORRELATION = 0.85;
const MIN_LEVEL_DBFS = -60;
const MAX_DROPOUT_MS = 100;

type PhoneAudio = {
	microphone: string;
	speaker: string;
};

const phoneAudio = JSON.parse(process.env.PMB887X_PHONES ?? "[]") as PhoneAudio[];
const reference = await readWav(new URL("harvard.wav", import.meta.url).pathname);

await withModems(async (channels) => {
	if (channels.length != 2 || phoneAudio.length != 2)
		throw new Error("the test needs two phones with audio files");

	await Promise.all(channels.map(registerInNetwork));
	const phones = await Promise.all(channels.map(async (at, i): Promise<Phone> => ({
		name: `phone ${i + 1}`,
		at,
		number: await getPhoneNumber(at),
	})));
	const [caller, callee] = phones as [Phone, Phone];
	const [callerAudio, calleeAudio] = phoneAudio as [PhoneAudio, PhoneAudio];

	await connectCall(caller, callee);
	await superviseCall(phones, async () => {
		await transmitSpeech(`${caller.name} -> ${callee.name}`, callerAudio, calleeAudio, reference);
		await transmitSpeech(`${callee.name} -> ${caller.name}`, calleeAudio, callerAudio, reference);
	});
	await releaseCall(caller, callee);
});

async function speak(microphone: string, speech: Wav) {
	const chunk = speech.rate * MICROPHONE_CHUNK_MS / 1000;
	const start = performance.now();
	for (let offset = 0; offset < speech.samples.length; offset += chunk) {
		await appendSamples(microphone, speech.samples.subarray(offset, offset + chunk));
		const next = start + (offset + chunk) * 1000 / speech.rate;
		await delay(Math.max(0, next - performance.now()));
	}
}

async function transmitSpeech(direction: string, from: PhoneAudio, to: PhoneAudio, speech: Wav) {
	await delay(SETTLE_MS);
	const recordStart = await getFileSize(to.speaker);
	await speak(from.microphone, speech);
	await delay(RECORD_MARGIN_MS);

	const result = compareSpeech(speech, await readWav(to.speaker, recordStart));
	console.log(
		`${direction}: delay ${result.delayMs} ms, band correlation ${result.bandCorrelation.toFixed(3)}, ` +
		`level ${result.levelDbfs.toFixed(1)} dBFS, ` +
		`longest dropout ${result.longestDropoutMs} ms ending at ${result.longestDropoutEndMs} ms`,
	);
	if (result.bandCorrelation < MIN_BAND_CORRELATION)
		throw new Error(`${direction}: band correlation below ${MIN_BAND_CORRELATION}`);
	if (result.levelDbfs < MIN_LEVEL_DBFS)
		throw new Error(`${direction}: speech level below ${MIN_LEVEL_DBFS} dBFS`);
	if (result.longestDropoutMs > MAX_DROPOUT_MS)
		throw new Error(`${direction}: dropout longer than ${MAX_DROPOUT_MS} ms`);
}
