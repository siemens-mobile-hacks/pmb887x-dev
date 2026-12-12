import assert from "node:assert/strict";
import { readFileSync } from "node:fs";

const source = readFileSync(new URL("../../recovery/font.c", import.meta.url), "utf8");

function loadFont(name: string) {
	const table = (suffix: string) => source.split(name + "_" + suffix + "[")[1]!.split("};")[0]!;
	const bitmap = table("bitmap").match(/0x[0-9A-F]{4}/g)!.map(Number);
	const glyphs = Array.from(table("glyphs").matchAll(/\{ ([\d, -]+) \}/g), match => {
		const [offset, width, height, x, y, advance] = match[1]!.split(", ").map(Number) as
			[number, number, number, number, number, number];
		return { offset, width, height, x, y, advance };
	});
	const masks = new Map<string, number[]>();
	return { bitmap, glyphs, masks };
}

const large = { regular: loadFont("font_regular_large"), bold: loadFont("font_bold_large"), line: 22, baseline: 16 };
const small = { regular: loadFont("font_regular_small"), bold: loadFont("font_bold_small"), line: 14, baseline: 11 };

function render(font: typeof large.regular, baseline: number, text: string) {
	const cached = font.masks.get(text);
	if (cached)
		return cached;
	const columns: number[] = [];
	let pen = 4;
	for (const character of text) {
		const glyph = font.glyphs[character.charCodeAt(0) - 32]!;
		const top = baseline - glyph.y - glyph.height;
		for (let row = 0; row < glyph.height; row++) {
			const bits = font.bitmap[glyph.offset + row]!;
			for (let x = 0; x < glyph.width; x++) {
				const column = pen + glyph.x + x;
				if (bits & (0x8000 >> x))
					columns[column] = (columns[column] ?? 0) | (1 << (top + row));
			}
		}
		pen += glyph.advance;
	}
	const mask = Array.from(columns.slice(columns.findIndex(Boolean)), value => value ?? 0);
	assert(mask.length, "Empty screen template");
	font.masks.set(text, mask);
	return mask;
}

export class Screen {
	readonly width: number;
	readonly height: number;
	readonly pixels: Buffer;
	readonly #layout;
	readonly #softkeys;
	readonly #lines;
	readonly #bands = new Map<number, { background: number, columns: Int32Array }>();

	constructor(ppm: Buffer) {
		const header = /^P6\s+(\d+)\s+(\d+)\s+255\n/.exec(ppm.toString("ascii", 0, 64));
		assert(header, "Expected QEMU PPM screen");
		this.width = Number(header[1]);
		this.height = Number(header[2]);
		this.pixels = ppm.subarray(header[0].length);
		assert.equal(this.pixels.length, this.width * this.height * 3);
		this.#layout = this.width >= 240 ? large : small;
		const { line } = this.#layout;
		this.#softkeys = this.height - line;
		this.#lines = Array.from({ length: Math.floor(this.#softkeys / line) - 2 }, (_, i) => (2 + i) * line);
	}

	#band(y: number) {
		const cached = this.#bands.get(y);
		if (cached)
			return cached;
		const start = y * this.width * 3;
		const counts = new Map<number, number>();
		let max = 0;
		let background = 0;
		for (let i = 0; i < this.width * this.#layout.line; i++) {
			const color = this.pixels.readUIntBE(start + i * 3, 3);
			const count = (counts.get(color) ?? 0) + 1;
			counts.set(color, count);
			if (count > max) {
				background = color;
				max = count;
			}
		}
		const columns = new Int32Array(this.width);
		for (let row = 0; row < this.#layout.line; row++) {
			for (let x = 0; x < this.width; x++) {
				if (this.pixels.readUIntBE(start + (row * this.width + x) * 3, 3) != background)
					columns[x] = columns[x]! | (1 << row);
			}
		}
		const band = { columns, background };
		this.#bands.set(y, band);
		return band;
	}

	#find(y: number, text: string, bold = false, exact = false) {
		const font = bold ? this.#layout.bold : this.#layout.regular;
		const mask = render(font, this.#layout.baseline, text);
		const { columns } = this.#band(y);
		for (let x = 0; x <= this.width - mask.length; x++) {
			if (!mask.every((value, i) => columns[x + i] == value))
				continue;
			const end = x + mask.length;
			if (!exact || !columns.subarray(end, end + 2 * font.glyphs[0]!.advance).some(Boolean))
				return true;
		}
		return false;
	}

	title(text: string) {
		return this.#find(this.#layout.line, text, true, true);
	}

	status(text: string) {
		return this.#find(0, text);
	}

	softkey(text: string) {
		return this.#find(this.#softkeys, text, true, true);
	}

	contains(text: string) {
		return this.#lines.some(y => this.#find(y, text));
	}

	selected(text: string, prefix: boolean) {
		return this.#lines.some(y => {
			const { background } = this.#band(y);
			const selected = Math.abs((background >> 16) - 48) <= 8 && Math.abs(((background >> 8) & 255) - 128) <= 8
				&& Math.abs((background & 255) - 224) <= 8;
			return selected && this.#find(y, text, false, !prefix);
		});
	}

	colors() {
		const colors = new Set<number>();
		for (let i = 0; i < this.pixels.length; i += 3)
			colors.add(this.pixels.readUIntBE(i, 3));
		return colors.size;
	}

	spinnerChanges(other: Screen) {
		let changed = 0;
		for (let y = this.height / 2; y < this.#softkeys; y++) {
			for (let x = this.width / 2 - 32; x < this.width / 2 + 32; x++) {
				const offset = 3 * (y * this.width + x);
				if (this.pixels.readUIntBE(offset, 3) != other.pixels.readUIntBE(offset, 3))
					changed++;
			}
		}
		return changed;
	}
}
