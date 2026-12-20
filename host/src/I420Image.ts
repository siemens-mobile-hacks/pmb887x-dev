import { mkdir, writeFile } from "node:fs/promises";
import { join, resolve } from "node:path";
import { crc32, deflateSync } from "node:zlib";

const NAME_PATTERN = /^[a-z0-9-]+$/;
const MAX_PIXELS = 4096 * 4096;
const PNG_SIGNATURE = Buffer.from([0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A]);
const PNG_COLOR_RGB = 2;
const RGB_BYTES = 3;

export class I420Image {
	#name: string;
	#width: number;
	#height: number;
	#data: Buffer;
	#size = 0;

	private constructor(name: string, width: number, height: number) {
		this.#name = name;
		this.#width = width;
		this.#height = height;
		this.#data = Buffer.alloc(width * height * 3 / 2);
	}

	static start(argument: string): I420Image {
		const [name = "", widthText = "", heightText = "", ...extra] = argument.split(" ");
		const width = Number(widthText);
		const height = Number(heightText);
		if (extra.length || !NAME_PATTERN.test(name))
			throw new Error("HOST-CMD IMAGE_I420 requires a name, a width and a height");
		if (!Number.isInteger(width) || !Number.isInteger(height) || width <= 0 || height <= 0)
			throw new Error("HOST-CMD IMAGE_I420 size must be positive");
		if (width % 2 || height % 2 || width * height > MAX_PIXELS)
			throw new Error("HOST-CMD IMAGE_I420 size must be even and at most 4096x4096");
		return new I420Image(name, width, height);
	}

	append(hex: string): boolean {
		const chunk = Buffer.from(hex.trim(), "hex");
		if (chunk.length * 2 != hex.trim().length || this.#size + chunk.length > this.#data.length)
			throw new Error(`invalid image data for ${this.#name}`);
		chunk.copy(this.#data, this.#size);
		this.#size += chunk.length;
		return this.#size == this.#data.length;
	}

	async save(directory: string): Promise<string> {
		await mkdir(directory, { recursive: true });
		const path = resolve(join(directory, `${this.#name}.png`));
		await writeFile(path, this.#encodePng());
		return path;
	}

	#encodePng(): Buffer {
		const width = this.#width;
		const height = this.#height;
		const lumaSize = width * height;
		const chromaWidth = width / 2;
		const rowSize = 1 + width * RGB_BYTES;
		const rows = Buffer.alloc(rowSize * height);
		for (let y = 0; y < height; y++) {
			for (let x = 0; x < width; x++) {
				const chroma = (y >> 1) * chromaWidth + (x >> 1);
				const luma = this.#data[y * width + x]!;
				const cb = this.#data[lumaSize + chroma]! - 128;
				const cr = this.#data[lumaSize + lumaSize / 4 + chroma]! - 128;
				const pixel = y * rowSize + 1 + x * RGB_BYTES;
				rows[pixel] = clampByte(luma + 1.402 * cr);
				rows[pixel + 1] = clampByte(luma - 0.344136 * cb - 0.714136 * cr);
				rows[pixel + 2] = clampByte(luma + 1.772 * cb);
			}
		}

		const header = Buffer.alloc(13);
		header.writeUInt32BE(width, 0);
		header.writeUInt32BE(height, 4);
		header[8] = 8;
		header[9] = PNG_COLOR_RGB;
		return Buffer.concat([
			PNG_SIGNATURE,
			encodeChunk("IHDR", header),
			encodeChunk("IDAT", deflateSync(rows)),
			encodeChunk("IEND", Buffer.alloc(0)),
		]);
	}
}

function clampByte(value: number): number {
	return Math.min(255, Math.max(0, Math.round(value)));
}

function encodeChunk(type: string, data: Buffer): Buffer {
	const chunk = Buffer.alloc(12 + data.length);
	chunk.writeUInt32BE(data.length, 0);
	chunk.write(type, 4, "ascii");
	data.copy(chunk, 8);
	chunk.writeUInt32BE(crc32(chunk.subarray(4, 8 + data.length)), 8 + data.length);
	return chunk;
}
