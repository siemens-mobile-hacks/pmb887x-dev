import { createConnection, type Socket } from "node:net";
import { setTimeout as delay } from "node:timers/promises";
import { usb } from "usb";

const VERSION = 0x0111;
const HEADER_SIZE = 48;

enum Command {
	Submit = 1,
	Unlink = 2,
	SubmitReply = 3,
	UnlinkReply = 4,
}

interface Request {
	input: boolean;
	length: number;
	timer: NodeJS.Timeout;
	resolve: (data: Buffer) => void;
	reject: (error: Error) => void;
}

export class UsbIpClient {
	#socket: Socket;
	#chunks: AsyncIterator<Buffer>;
	#device = 0;
	#sequence = 0;
	#requests = new Map<number, Request>();
	#unlinks = new Map<number, number>();
	#buffer = Buffer.alloc(0);

	private constructor(socket: Socket) {
		this.#socket = socket;
		this.#chunks = socket[Symbol.asyncIterator]();
	}

	static async attach(
		address: string,
		timeoutMs: number,
		matches: (vid: number, pid: number, rev: number) => boolean
	) {
		const url = new URL("tcp://" + address);
		const host = url.hostname.startsWith("[") ? url.hostname.slice(1, -1) : url.hostname;
		const deadline = performance.now() + timeoutMs;
		while (performance.now() < deadline) {
			const socket = createConnection({ host, port: Number(url.port), noDelay: true });
			const client = new UsbIpClient(socket);
			const importTimer = setTimeout(() => socket.destroy(new Error("USB/IP import timeout")), 3000);
			try {
				const request = Buffer.alloc(40);
				request.writeUInt16BE(VERSION);
				request.writeUInt16BE(0x8003, 2);
				request.write("1-1", 8);
				socket.write(request);
				const reply = await client.#read(8);
				if (reply.readUInt16BE() != VERSION || reply.readUInt16BE(2) != 3)
					throw new Error("Invalid USB/IP import reply");
				if (reply.readUInt32BE(4) == 0) {
					const device = await client.#read(312);
					if (!matches(device.readUInt16BE(300), device.readUInt16BE(302), device.readUInt16BE(304)))
						throw new Error("Unexpected USB/IP device");
					client.#device = (device.readUInt32BE(288) << 16) | device.readUInt32BE(292);
					clearTimeout(importTimer);
					void client.#receive();
					await client.control(0, 9, device.readUInt8(309), 0, Buffer.alloc(0));
					return client;
				}
			} catch (error) {
				socket.destroy();
				throw error;
			} finally {
				clearTimeout(importTimer);
			}
			socket.destroy();
			await delay(25);
		}
		throw new Error("USB/IP device did not enumerate");
	}

	async #read(size: number) {
		while (this.#buffer.length < size) {
			const chunk = await this.#chunks.next();
			if (chunk.done)
				throw new Error("USB/IP connection closed");
			this.#buffer = Buffer.concat([this.#buffer, chunk.value]);
		}
		const data = this.#buffer.subarray(0, size);
		this.#buffer = this.#buffer.subarray(size);
		return data;
	}

	async #receive() {
		try {
			while (true) {
				const header = await this.#read(HEADER_SIZE);
				const command = header.readUInt32BE();
				const sequence = header.readUInt32BE(4);
				const status = header.readInt32BE(20);
				const length = header.readUInt32BE(24);
				if (command == Command.UnlinkReply) {
					const target = this.#unlinks.get(sequence);
					this.#unlinks.delete(sequence);
					if (target === undefined)
						throw new Error("Unexpected USB/IP unlink reply");
					const request = this.#requests.get(target);
					if (request && status == -104) {
						this.#requests.delete(target);
						clearTimeout(request.timer);
						const errno = usb.LIBUSB_TRANSFER_TIMED_OUT;
						request.reject(Object.assign(new Error("USB/IP transfer timed out"), { errno }));
					}
					continue;
				}
				const request = this.#requests.get(sequence);
				if (command != Command.SubmitReply || !request || length > request.length)
					throw new Error("Invalid USB/IP transfer reply");
				const data = request.input ? await this.#read(length) : Buffer.alloc(0);
				this.#requests.delete(sequence);
				clearTimeout(request.timer);
				if (status != 0) {
					const errno = status == -32 ? usb.LIBUSB_TRANSFER_STALL : usb.LIBUSB_TRANSFER_ERROR;
					request.reject(Object.assign(new Error(`USB/IP status ${status}`), { errno }));
				} else if (!request.input && length != request.length) {
					request.reject(new Error("Short USB/IP write"));
				} else {
					request.resolve(data);
				}
			}
		} catch (error) {
			for (const request of this.#requests.values()) {
				clearTimeout(request.timer);
				request.reject(error as Error);
			}
			this.#requests.clear();
			this.close();
		}
	}

	#header(command: Command) {
		const header = Buffer.alloc(HEADER_SIZE);
		header.writeUInt32BE(command);
		header.writeUInt32BE(++this.#sequence, 4);
		header.writeUInt32BE(this.#device, 8);
		return header;
	}

	transfer(endpoint: number, data: Buffer | number, timeoutMs = 500, setup?: Buffer) {
		if (this.#socket.destroyed)
			throw new Error("USB/IP device disconnected");
		const header = this.#header(Command.Submit);
		const sequence = this.#sequence;
		const input = typeof data == "number";
		const length = input ? data : data.length;
		header.writeUInt32BE(Number(input), 12);
		header.writeUInt32BE(endpoint & 0x7F, 16);
		header.writeUInt32BE(length, 24);
		setup?.copy(header, 40);
		return new Promise<Buffer>((resolve, reject) => {
			const timer = setTimeout(() => {
				const unlink = this.#header(Command.Unlink);
				unlink.writeUInt32BE(sequence, 20);
				this.#unlinks.set(this.#sequence, sequence);
				this.#socket.write(unlink);
				request.timer = setTimeout(() => this.close(), 1000);
			}, timeoutMs);
			const request = { input, length, timer, resolve, reject };
			this.#requests.set(sequence, request);
			this.#socket.write(input ? header : Buffer.concat([header, data]));
		});
	}

	control(type: number, request: number, value: number, index: number, data: number | Buffer) {
		const setup = Buffer.alloc(8);
		setup.writeUInt8(type);
		setup.writeUInt8(request, 1);
		setup.writeUInt16LE(value, 2);
		setup.writeUInt16LE(index, 4);
		setup.writeUInt16LE(typeof data == "number" ? data : data.length, 6);
		return this.transfer(0, data, 500, setup);
	}

	close() {
		this.#socket.destroy();
	}
}
