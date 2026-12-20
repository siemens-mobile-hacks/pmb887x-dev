import { appendFile, readFile, stat } from "node:fs/promises";

const FRAME_MS = 10;
const SPECTRUM_SIZE = 256;
const BAND_EDGES_HZ = [200, 300, 450, 650, 900, 1250, 1700, 2300, 3400];
const SPEECH_ACTIVE_BELOW_PEAK_DB = 30;
const DROPOUT_BELOW_EXPECTED_DB = 30;
const FULL_SCALE = 32768;

const WINDOW = Array.from({ length: SPECTRUM_SIZE }, (_, n) => 0.5 - 0.5 * Math.cos(2 * Math.PI * n / SPECTRUM_SIZE));
const COSINES = Array.from({ length: SPECTRUM_SIZE }, (_, n) => Math.cos(2 * Math.PI * n / SPECTRUM_SIZE));
const SINES = Array.from({ length: SPECTRUM_SIZE }, (_, n) => Math.sin(2 * Math.PI * n / SPECTRUM_SIZE));

export type Wav = {
	rate: number;
	samples: Int16Array;
};

export type SpeechComparison = {
	delayMs: number;
	bandCorrelation: number;
	levelDbfs: number;
	longestDropoutMs: number;
	longestDropoutEndMs: number;
};

function findChunk(data: Buffer, id: string) {
	let offset = 12;
	while (offset + 8 <= data.length) {
		const size = data.readUInt32LE(offset + 4);
		if (data.toString("ascii", offset, offset + 4) == id)
			return offset + 8;
		offset += 8 + size + (size & 1);
	}
	throw new Error(`WAV has no ${id} chunk`);
}

export async function readWav(path: string, fromByte = 0): Promise<Wav> {
	const data = await readFile(path);
	const format = findChunk(data, "fmt ");
	const channels = data.readUInt16LE(format + 2);
	const bits = data.readUInt16LE(format + 14);
	if (data.readUInt16LE(format) != 1 || channels != 1 || bits != 16)
		throw new Error(`${path}: expected mono 16-bit PCM`);

	const start = Math.max(findChunk(data, "data"), fromByte);
	const pcm = data.subarray(start, start + ((data.length - start) & ~1));
	const samples = new Int16Array(pcm.length / 2);
	for (let i = 0; i < samples.length; i++)
		samples[i] = pcm.readInt16LE(i * 2);
	return { rate: data.readUInt32LE(format + 4), samples };
}

export async function appendSamples(path: string, samples: Int16Array) {
	const pcm = Buffer.alloc(samples.length * 2);
	samples.forEach((sample, i) => pcm.writeInt16LE(sample, i * 2));
	await appendFile(path, pcm);
}

export async function getFileSize(path: string) {
	return (await stat(path)).size;
}

function toDb(power: number) {
	return 10 * Math.log10(power + 1e-12);
}

function frameLevels(wav: Wav) {
	const frameSize = wav.rate * FRAME_MS / 1000;
	const levels: number[] = [];
	for (let start = 0; start + frameSize <= wav.samples.length; start += frameSize) {
		let power = 0;
		for (let i = start; i < start + frameSize; i++)
			power += (wav.samples[i]! / FULL_SCALE) ** 2;
		levels.push(toDb(power / frameSize));
	}
	return levels;
}

function correlate(a: number[], b: number[]) {
	const n = Math.min(a.length, b.length);
	let meanA = 0;
	let meanB = 0;
	for (let i = 0; i < n; i++) {
		meanA += a[i]!;
		meanB += b[i]!;
	}
	meanA /= n;
	meanB /= n;
	let ab = 0;
	let aa = 0;
	let bb = 0;
	for (let i = 0; i < n; i++) {
		const da = a[i]! - meanA;
		const db = b[i]! - meanB;
		ab += da * db;
		aa += da * da;
		bb += db * db;
	}
	return ab / Math.sqrt(aa * bb + 1e-12);
}

function findDelayFrames(reference: number[], recording: number[]) {
	let best = { lag: 0, correlation: -Infinity };
	for (let lag = 0; lag + reference.length <= recording.length; lag++) {
		const correlation = correlate(reference, recording.slice(lag, lag + reference.length));
		if (correlation > best.correlation)
			best = { lag, correlation };
	}
	if (best.correlation == -Infinity)
		throw new Error(`recording (${recording.length * FRAME_MS} ms) is shorter than the reference`);
	return best.lag;
}

function bandLevels(wav: Wav, firstFrame: number, frameCount: number) {
	const frameSize = wav.rate * FRAME_MS / 1000;
	const bands = BAND_EDGES_HZ.slice(1).map((high, i) => ({
		low: Math.ceil(BAND_EDGES_HZ[i]! * SPECTRUM_SIZE / wav.rate),
		high: Math.floor(high * SPECTRUM_SIZE / wav.rate),
	}));
	const levels = bands.map(() => [] as number[]);
	for (let frame = firstFrame; frame < firstFrame + frameCount; frame++) {
		const start = frame * frameSize;
		bands.forEach((band, b) => {
			let power = 0;
			for (let k = band.low; k <= band.high; k++) {
				let re = 0;
				let im = 0;
				for (let n = 0; n < SPECTRUM_SIZE; n++) {
					const sample = (wav.samples[start + n] ?? 0) * WINDOW[n]! / FULL_SCALE;
					const phase = (k * n) % SPECTRUM_SIZE;
					re += sample * COSINES[phase]!;
					im -= sample * SINES[phase]!;
				}
				power += re * re + im * im;
			}
			levels[b]!.push(toDb(power));
		});
	}
	return levels;
}

export function compareSpeech(reference: Wav, recording: Wav): SpeechComparison {
	if (reference.rate != recording.rate)
		throw new Error(`sample rates differ: ${reference.rate} and ${recording.rate} Hz`);

	const referenceLevels = frameLevels(reference);
	const recordingLevels = frameLevels(recording);
	const delay = findDelayFrames(referenceLevels, recordingLevels);
	const speechThreshold = Math.max(...referenceLevels) - SPEECH_ACTIVE_BELOW_PEAK_DB;
	const speechFrames = referenceLevels.flatMap((level, frame) => level > speechThreshold ? [frame] : []);
	const powerDb = (levels: number[], offset: number) =>
		toDb(speechFrames.reduce((sum, frame) => sum + 10 ** (levels[offset + frame]! / 10), 0) / speechFrames.length);
	const level = powerDb(recordingLevels, delay);
	const gain = level - powerDb(referenceLevels, 0);

	let longestDropout = 0;
	let longestDropoutEnd = 0;
	let dropout = 0;
	referenceLevels.forEach((referenceLevel, frame) => {
		const expected = referenceLevel + gain;
		const lost = referenceLevel > speechThreshold &&
			recordingLevels[delay + frame]! < expected - DROPOUT_BELOW_EXPECTED_DB;
		dropout = lost ? dropout + 1 : 0;
		if (dropout > longestDropout) {
			longestDropout = dropout;
			longestDropoutEnd = frame + 1;
		}
	});

	const referenceBands = bandLevels(reference, 0, referenceLevels.length);
	const recordingBands = bandLevels(recording, delay, referenceLevels.length);
	const correlations = referenceBands.map((levels, b) => correlate(levels, recordingBands[b]!));

	return {
		delayMs: delay * FRAME_MS,
		bandCorrelation: correlations.reduce((sum, value) => sum + value, 0) / correlations.length,
		levelDbfs: level,
		longestDropoutMs: longestDropout * FRAME_MS,
		longestDropoutEndMs: longestDropoutEnd * FRAME_MS,
	};
}
