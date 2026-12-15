import { readFileSync, writeFileSync } from "node:fs";

import { Command, InvalidArgumentError } from "commander";

import { formatHex, parseInteger } from "./utils.ts";

enum ScriptFormat {
	PMB8875 = "pmb8875",
	PMB8876 = "pmb8876",
}

interface ScriptInfo {
	offset: number;
	format: ScriptFormat;
	wordCount: number;
	version: number;
	hwids: number[];
	maskRom: number;
}

interface ScriptLayout {
	format: ScriptFormat;
	hwidCount: number;
	headerWords: number;
	entryCount: number;
}

const FLASH_BASE = 0xa0000000;
const HEADER_WORDS_MAX = 0x1b;
const VOLUME_SET_WORDS = 6;
const LAYOUTS: ScriptLayout[] = [
	{ format: ScriptFormat.PMB8876, hwidCount: 2, headerWords: 0x1b, entryCount: 5 },
	{ format: ScriptFormat.PMB8875, hwidCount: 2, headerWords: 0x17, entryCount: 3 },
	{ format: ScriptFormat.PMB8875, hwidCount: 1, headerWords: 0x15, entryCount: 2 },
];
const OPCODE_CALL_FUN_T = 0x3e;
const OPCODE_CALL_SUB_C = 0x3f;

const program = new Command()
	.name("audio-script")
	.description("Find and export the Siemens audio routing scripts of a fullflash");

program.command("list")
	.argument("<fullflash>")
	.action((fullflash: string) => {
		for (const script of findScripts(readFileSync(fullflash))) {
			const hwids = script.hwids.map((hwid) => formatHex(hwid, 4)).join("/");
			console.log(`${formatHex(FLASH_BASE + script.offset, 8)} ${script.format} ` +
				`version ${formatHex(script.version, 4)} hwid ${hwids} ` +
				`mask ROM ${formatHex(script.maskRom, 4)} ${formatHex(script.wordCount, 4)} words`);
		}
	});

program.command("export")
	.argument("<fullflash>")
	.argument("<output>")
	.option("--offset <offset>", "file offset of the script when the fullflash holds several", parseOffset)
	.action((fullflash: string, output: string, options: { offset?: number }) => {
		const flash = readFileSync(fullflash);
		const scripts = findScripts(flash)
			.filter((script) => options.offset == null || script.offset == options.offset);
		if (scripts.length != 1)
			throw new Error(`${scripts.length} scripts match, select one with --offset`);
		const script = scripts[0]!;
		writeFileSync(output, flash.subarray(script.offset, script.offset + script.wordCount * 2));
		console.log(`exported ${formatHex(FLASH_BASE + script.offset, 8)}, ${script.wordCount * 2} bytes to ${output}`);
	});

await program.parseAsync();

function parseOffset(text: string): number {
	const offset = parseInteger(text);
	if (offset == null)
		throw new InvalidArgumentError("expected an integer");
	return offset;
}

function detectLayout(words: number[]): ScriptLayout | undefined {
	return LAYOUTS.find((layout) => hasFormatWords(words, layout) && hasValidVolumeSets(words, layout));
}

function hasFormatWords(words: number[], layout: ScriptLayout): boolean {
	if (layout.format == ScriptFormat.PMB8876)
		return words[0x15] == 2 && (words[0x17] == 1 || words[0x17] == 2) && words[0x18] == 4;
	if (layout.hwidCount == 1)
		return words[0x11] == 3 && words[0x13] == 3 && words[0x14] == 8;
	return words[0x13] == 3 && words[0x15] == 3 && (words[0x16] == 5 || words[0x16] == 0xa);
}

function hasValidVolumeSets(words: number[], layout: ScriptLayout): boolean {
	const firstSet = 2 + layout.hwidCount;
	return [firstSet, firstSet + VOLUME_SET_WORDS].every((volumeSet) => {
		const [defaultLevel, , minimum, , maximum] = words.slice(volumeSet, volumeSet + VOLUME_SET_WORDS);
		return minimum! <= defaultLevel! && defaultLevel! <= maximum!;
	});
}

function readWords(flash: Buffer, offset: number, maxCount: number): number[] {
	const count = Math.min(maxCount, (flash.length - offset) >> 1);
	const words: number[] = [];
	for (let i = 0; i < count; i++)
		words.push(flash.readUInt16LE(offset + i * 2));
	return words;
}

function findSizeTableEntry(flash: Buffer, offset: number): number | undefined {
	const pointer = Buffer.alloc(4);
	pointer.writeUInt32LE(FLASH_BASE + offset);
	for (let position = flash.indexOf(pointer); position >= 4; position = flash.indexOf(pointer, position + 1)) {
		if (position % 4 == 0 && flash.readUInt16LE(position - 2) == 0)
			return flash.readUInt16LE(position - 4);
	}
	return undefined;
}

function findScripts(flash: Buffer): ScriptInfo[] {
	const scripts: ScriptInfo[] = [];
	for (let offset = 0; offset + HEADER_WORDS_MAX * 2 <= flash.length; offset += 2) {
		if (flash.readUInt16LE(offset + 0x15 * 2) != 2 && flash.readUInt16LE(offset + 0x13 * 2) != 3)
			continue;
		const header = readWords(flash, offset, HEADER_WORDS_MAX);
		const layout = detectLayout(header);
		if (layout == null)
			continue;
		const reachedWords = measureScript(readWords(flash, offset, 0x8000), layout);
		if (reachedWords == null)
			continue;
		const tableWords = findSizeTableEntry(flash, offset);
		scripts.push({
			offset,
			format: layout.format,
			wordCount: tableWords != null && tableWords >= reachedWords ? tableWords : reachedWords,
			version: header[0]!,
			hwids: header.slice(1, 1 + layout.hwidCount),
			maskRom: header[1 + layout.hwidCount]!,
		});
	}
	return scripts;
}

function measureScript(words: number[], layout: ScriptLayout): number | undefined {
	try {
		return walkScript((index) => {
			const word = words[index];
			if (word == null)
				throw new RangeError(`word ${index} outside the image`);
			return word;
		}, layout);
	} catch (error) {
		if (error instanceof RangeError)
			return undefined;
		throw error;
	}
}

function walkScript(at: (index: number) => number, layout: ScriptLayout): number {
	const visited = new Set<number>();
	let end = layout.headerWords;
	const pending: number[] = [];
	const entryBase = 2 + layout.hwidCount + 2 * VOLUME_SET_WORDS;
	for (let i = 0; i < layout.entryCount; i++)
		pending.push(at(entryBase + i));

	while (pending.length > 0) {
		const node = pending.pop()!;
		if (visited.has(node))
			continue;
		if (node < layout.headerWords)
			throw new RangeError(`node ${node} inside the header`);
		visited.add(node);

		const selector = at(node) >> 9;
		const branchCount = selector == 0 ? 1 : at(node) & 0x3f;
		let pc = node + 1;
		for (let branch = 0; branch < branchCount; branch++) {
			const items = at(pc) >> 10;
			const next = pc + (items != 0 ? at(pc) & 0x3ff : 1);
			let command = pc + 1;
			for (let item = 0; item < items; item++) {
				const word = at(command);
				const count = word & 0x3f;
				const dataWords = (word & 0x80) != 0 ? (count + 1) >> 1 : count;
				const opcode = word >> 9;
				if (opcode == OPCODE_CALL_SUB_C) {
					pending.push(at(command + 1));
				} else if (opcode == OPCODE_CALL_FUN_T) {
					const template = at(command + 1);
					const templateCount = at(template + 2) & 0x3f;
					end = Math.max(end, template + 3 + templateCount);
				}
				command += 1 + dataWords;
			}
			end = Math.max(end, next, command);
			pc = next;
		}
	}
	at(end - 1);
	return end;
}
