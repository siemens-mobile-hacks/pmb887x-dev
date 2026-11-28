import { readFileSync } from "node:fs";
import { join } from "node:path";
import { crc32 } from "node:zlib";

import { AsyncSerialPort, BSLStatus, EBL, loadBootCode } from "@sie-js/serial";

import type { Platform } from "./header.ts";
import { compressLz4Block, createLz4HashTable } from "./lz4.ts";
import { formatHex } from "./utils.ts";

const PRELOADER_DIR = join(import.meta.dirname, "..", "..", "boot");
const PROTOCOL_VERSION = 2;
const REQUEST_SYNC = 0x89;
const REQUEST_HEADER_SIZE = 24;
const INFO_SIZE = 8;
const READY_TIMEOUT_MS = 2000;
const RESPONSE_TIMEOUT_MS = 1000;
const RESYNC_IDLE_MS = 300;
const REQUEST_ATTEMPTS = 5;
const UART_FRAME_BITS = 10;
const MEMORY_CRC_BYTES_PER_MS = 100;
const FEATURE_LZ4 = 1 << 0;
const FEATURE_SET_SPEED = 1 << 1;
const NO_DATA = Buffer.alloc(0);

const DWD_CODE_LINK = 0x1AE0;
const DWD_COPY_LEN = 0x89C;
const DWD_COPY_SRC = 0x2760;

enum Command {
	GO = 0x47,
	HELLO = 0x48,
	SET_SPEED = 0x53,
	WRITE = 0x57,
}

enum Encoding {
	RAW,
	LZ4,
}

enum Status {
	NAK = 0x1C,
	OK = 0xC1,
}

type Request = {
	command: Command;
	encoding: Encoding;
	address: number;
	argument: number;
	payload: Buffer;
	memory: Buffer;
};

type Info = {
	features: number;
	maxPayloadSize: number;
};

function encodeRequest(request: Request) {
	const header = Buffer.alloc(REQUEST_HEADER_SIZE);
	header.writeUInt8(request.command, 0);
	header.writeUInt8(request.encoding, 1);
	header.writeUInt16LE(request.payload.length, 2);
	header.writeUInt32LE(request.address, 4);
	header.writeUInt32LE(request.memory.length, 8);
	header.writeUInt32LE(crc32(request.memory), 12);
	header.writeUInt32LE(request.argument, 16);
	header.writeUInt32LE(crc32(header.subarray(0, 20)), 20);
	return Buffer.concat([Buffer.from([REQUEST_SYNC]), header, request.payload]);
}

function decodeInfo(data: Buffer): Info | undefined {
	if (data.readUInt32LE(4) != crc32(data.subarray(0, 4)))
		return undefined;
	if (data.readUInt8(0) != PROTOCOL_VERSION)
		throw new Error(`unsupported preloader protocol version ${data.readUInt8(0)}`);
	return { features: data.readUInt8(1), maxPayloadSize: data.readUInt16LE(2) };
}

export class Preloader {
	#port: AsyncSerialPort;
	#platform: Platform;
	#isSecureBoot: boolean = false;
	#bootLoader: string = "unknown";
	#detectedCPU: string = "unknown";
	#features = 0;
	#maxPayloadSize = 0;

	constructor(port: AsyncSerialPort, platform: Platform) {
		this.#port = port;
		this.#platform = platform;
	}

	async connect() {
		const result = await loadBootCode(this.#port, ({ cpu }) => {
			return readFileSync(join(PRELOADER_DIR, `preloader-${this.#platform}-${cpu}.bin`));
		});
		if (!result.success)
			throw new Error(`BSL: ${result.error}`);
		if (result.status != BSLStatus.SUCCESS && result.status != BSLStatus.DWD_BOOTLOADER)
			throw new Error(`BSL: ${BSLStatus[result.status]}`);

		this.#detectedCPU = result.cpu;

		if (result.status == BSLStatus.DWD_BOOTLOADER) {
			const preloaderFile = join(PRELOADER_DIR, "dwd-usb-preloader-apoxi-pmb8876.bin");
			const preloaderBuffer = readFileSync(preloaderFile);

			const payloadBuffer = Buffer.alloc(0x800);
			payloadBuffer.writeUInt16LE(DWD_COPY_LEN, 0);
			preloaderBuffer.copy(payloadBuffer, 0x14);
			payloadBuffer.writeUInt32LE(DWD_CODE_LINK, 0x678);

			const ebl = new EBL(this.#port);
			await ebl.connect({ skipBSL: true });

			const eblInfo = ebl.getInfo();
			this.#bootLoader = `${eblInfo.name} ${eblInfo.major}.${eblInfo.minor} (0x${eblInfo.mode.toString(16).toUpperCase()})`;

			const flashInfo = await ebl.getFlashInfo();
			await ebl.selectFlashDriver(flashInfo);

			await ebl.setAddress(0x60000000 + DWD_COPY_SRC);
			await ebl.sendPacket(0x803, payloadBuffer);
		} else {
			this.#bootLoader = "BSL";
		}

		const info = await this.#receiveInfo(READY_TIMEOUT_MS) ?? await this.#queryInfo();
		this.#features = info.features;
		this.#maxPayloadSize = info.maxPayloadSize;
	}

	getDetectedCPU() {
		return this.#detectedCPU;
	}

	getBootLoader() {
		return this.#bootLoader;
	}

	isSecureBoot() {
		return this.#isSecureBoot;
	}

	async setSpeed(baudRate: number) {
		if ((this.#features & FEATURE_SET_SPEED) == 0 || baudRate == this.#port.baudRate)
			return;
		await this.#port.write(encodeRequest(this.#createRequest(Command.SET_SPEED, baudRate)));
		await this.#port.drain();
		await this.#port.update({ baudRate });
		await this.#queryInfo();
	}

	async writePayload(address: number, data: Buffer) {
		const hashTable = createLz4HashTable();
		for (let offset = 0; offset < data.length; offset += this.#maxPayloadSize) {
			const memory = data.subarray(offset, offset + this.#maxPayloadSize);
			const request: Request = {
				command: Command.WRITE,
				encoding: Encoding.RAW,
				address: address + offset,
				argument: 0,
				payload: memory,
				memory,
			};

			if ((this.#features & FEATURE_LZ4) != 0) {
				const compressed = compressLz4Block(memory, hashTable);
				if (compressed.length != 0 && compressed.length < memory.length) {
					request.encoding = Encoding.LZ4;
					request.payload = compressed;
				}
			}
			await this.#sendCommand(request);
		}
	}

	async execute(entryAddress: number, imageAddress: number, image: Buffer) {
		await this.#sendCommandOnce({
			command: Command.GO,
			encoding: Encoding.RAW,
			address: imageAddress,
			argument: entryAddress,
			payload: NO_DATA,
			memory: image,
		});
	}

	#createRequest(command: Command, argument: number): Request {
		return { command, encoding: Encoding.RAW, address: 0, argument, payload: NO_DATA, memory: NO_DATA };
	}

	async #queryInfo() {
		for (let attempt = 0; attempt < REQUEST_ATTEMPTS; attempt++) {
			const request = this.#createRequest(Command.HELLO, 0);
			await this.#port.write(encodeRequest(request));
			const info = await this.#receiveInfo(this.#getResponseTimeoutMs(request));
			if (info !== undefined)
				return info;
			await this.#port.discardUntilIdle(RESYNC_IDLE_MS, RESPONSE_TIMEOUT_MS);
		}
		throw new Error("preloader did not answer HELLO");
	}

	async #sendCommandOnce(request: Request) {
		await this.#port.write(encodeRequest(request));
		if (await this.#port.readByte(this.#getResponseTimeoutMs(request)) != Status.OK)
			throw new Error(`preloader did not accept ${Command[request.command]}`);
	}

	async #sendCommand(request: Request) {
		for (let attempt = 0; attempt < REQUEST_ATTEMPTS; attempt++) {
			await this.#port.write(encodeRequest(request));
			if (await this.#port.readByte(this.#getResponseTimeoutMs(request)) == Status.OK)
				return;
			await this.#port.discardUntilIdle(RESYNC_IDLE_MS, RESPONSE_TIMEOUT_MS);
		}
		throw new Error(`preloader did not accept ${Command[request.command]} at 0x${formatHex(request.address, 8)}`);
	}

	#getResponseTimeoutMs(request: Request) {
		const frameSize = 1 + REQUEST_HEADER_SIZE + request.payload.length;
		const transferMs = frameSize * UART_FRAME_BITS * 1000 / this.#port.baudRate;
		const memoryCrcMs = request.memory.length / MEMORY_CRC_BYTES_PER_MS;
		return RESPONSE_TIMEOUT_MS + transferMs + memoryCrcMs;
	}

	async #receiveInfo(timeoutMs: number) {
		const data = await this.#port.read(INFO_SIZE, timeoutMs);
		if (data?.length != INFO_SIZE)
			return undefined;
		return decodeInfo(data);
	}
}
