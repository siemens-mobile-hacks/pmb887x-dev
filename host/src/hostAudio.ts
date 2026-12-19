import { spawn } from "node:child_process";
import { mkdtemp, rm, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";

export const PLAYBACK_RATE_HZ = 48000;
const FADE_MS = 10;
const FULL_SCALE = 32767;
const WAV_HEADER_BYTES = 44;

type ToneRequest = {
	frequencyHz: number;
	durationMs: number;
	levelDb: number;
};

export async function playHostTone(argument: string): Promise<void> {
	const tone = decodeToneRequest(argument);
	const directory = await mkdtemp(join(tmpdir(), "host-tone-"));
	try {
		const path = join(directory, "tone.wav");
		await writeFile(path, encodeWav(generateTone(tone)));
		await runPlayer(path);
	} finally {
		await rm(directory, { recursive: true, force: true });
	}
}

function decodeToneRequest(argument: string): ToneRequest {
	const fields = new Map(argument.trim().split(/\s+/).map((field) => {
		const [key = "", value = ""] = field.split("=");
		return [key, Number(value)];
	}));
	const frequencyHz = fields.get("hz");
	const durationMs = fields.get("ms");
	const levelDb = fields.get("db");
	if (frequencyHz === undefined || durationMs === undefined || levelDb === undefined)
		throw new Error("HOST-CMD AUDIO_PLAY requires hz=, ms= and db=");
	if (!(frequencyHz > 0 && frequencyHz < PLAYBACK_RATE_HZ / 2))
		throw new Error(`HOST-CMD AUDIO_PLAY frequency must be between 0 and ${PLAYBACK_RATE_HZ / 2} Hz`);
	if (!(durationMs > 0))
		throw new Error("HOST-CMD AUDIO_PLAY duration must be positive");
	if (!(levelDb <= 0))
		throw new Error("HOST-CMD AUDIO_PLAY level must not exceed 0 dBFS");
	return { frequencyHz, durationMs, levelDb };
}

export function generateTone({ frequencyHz, durationMs, levelDb }: ToneRequest) {
	const frameCount = Math.round(PLAYBACK_RATE_HZ * durationMs / 1000);
	const fadeFrames = PLAYBACK_RATE_HZ * FADE_MS / 1000;
	const amplitude = FULL_SCALE * 10 ** (levelDb / 20);
	const data = Buffer.alloc(frameCount * 2);
	for (let i = 0; i < frameCount; i++) {
		const envelope = Math.min(1, i / fadeFrames, (frameCount - i) / fadeFrames);
		const sample = amplitude * envelope * Math.sin(2 * Math.PI * frequencyHz * i / PLAYBACK_RATE_HZ);
		data.writeInt16LE(Math.round(sample), i * 2);
	}
	return data;
}

function encodeWav(samples: Buffer) {
	const header = Buffer.alloc(WAV_HEADER_BYTES);
	header.write("RIFF", 0);
	header.writeUInt32LE(WAV_HEADER_BYTES - 8 + samples.length, 4);
	header.write("WAVEfmt ", 8);
	header.writeUInt32LE(16, 16);
	header.writeUInt16LE(1, 20);
	header.writeUInt16LE(1, 22);
	header.writeUInt32LE(PLAYBACK_RATE_HZ, 24);
	header.writeUInt32LE(PLAYBACK_RATE_HZ * 2, 28);
	header.writeUInt16LE(2, 32);
	header.writeUInt16LE(16, 34);
	header.write("data", 36);
	header.writeUInt32LE(samples.length, 40);
	return Buffer.concat([header, samples]);
}

function getPlayerCommand(path: string): [string, string[]] {
	if (process.platform == "darwin")
		return ["afplay", [path]];
	if (process.platform == "win32") {
		const quotedPath = path.replaceAll("'", "''");
		return ["powershell", ["-NoProfile", "-NonInteractive", "-Command",
			`(New-Object Media.SoundPlayer '${quotedPath}').PlaySync()`]];
	}
	return ["pw-play", [path]];
}

function runPlayer(path: string): Promise<void> {
	const [command, args] = getPlayerCommand(path);
	const player = spawn(command, args, { stdio: ["ignore", "ignore", "inherit"] });
	return new Promise<void>((resolve, reject) => {
		player.on("error", reject);
		player.on("exit", (code) => {
			if (code == 0) {
				resolve();
			} else {
				reject(new Error(`${command} exited with status ${code}`));
			}
		});
	});
}
