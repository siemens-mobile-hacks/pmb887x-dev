import { compressBlock, compressBound, decompressBlock } from "lz4js";

const HASH_TABLE_SIZE = 1 << 16;

export function createLz4HashTable() {
	return new Uint32Array(HASH_TABLE_SIZE);
}

export function compressLz4Block(block: Buffer, hashTable: Uint32Array) {
	const output = Buffer.alloc(compressBound(block.length));
	hashTable.fill(0);
	const size = compressBlock(block, output, 0, block.length, hashTable);
	return output.subarray(0, size);
}

export function decompressLz4Block(block: Buffer, size: number) {
	const output = Buffer.alloc(size);
	if (decompressBlock(block, output, 0, block.length, 0) != size)
		throw new Error("LZ4 block has an unexpected size");
	return output;
}
