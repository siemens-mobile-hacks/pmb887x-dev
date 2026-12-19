export type ToneLevel = {
	toneDbfs: number;
	rmsDbfs: number;
};

const FULL_SCALE = 32768;
const BAND_PERCENT = 5;
const BAND_STEP_HZ = 2;

export function measureTone(samples: Int16Array, sampleRateHz: number, frequencyHz: number): ToneLevel {
	let peak = 0;
	const lowHz = frequencyHz * (100 - BAND_PERCENT) / 100;
	const highHz = frequencyHz * (100 + BAND_PERCENT) / 100;
	for (let hz = lowHz; hz <= highHz; hz += BAND_STEP_HZ)
		peak = Math.max(peak, goertzelAmplitude(samples, sampleRateHz, hz));
	let energy = 0;
	for (const sample of samples)
		energy += sample * sample;
	return { toneDbfs: toDbfs(peak), rmsDbfs: toDbfs(Math.sqrt(energy / samples.length)) };
}

function goertzelAmplitude(samples: Int16Array, sampleRateHz: number, frequencyHz: number) {
	const coefficient = 2 * Math.cos(2 * Math.PI * frequencyHz / sampleRateHz);
	let previous = 0;
	let before = 0;
	for (const sample of samples)
		[previous, before] = [sample + coefficient * previous - before, previous];
	const power = previous * previous + before * before - coefficient * previous * before;
	return 2 * Math.sqrt(Math.max(power, 0)) / samples.length;
}

function toDbfs(amplitude: number) {
	return 20 * Math.log10(amplitude / FULL_SCALE + 1e-10);
}
