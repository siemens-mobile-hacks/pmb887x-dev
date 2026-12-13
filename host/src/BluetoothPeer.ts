import { spawn, type ChildProcessWithoutNullStreams } from "node:child_process";
import { createInterface } from "node:readline";
import { fileURLToPath } from "node:url";

import { bluetoothHost, validateAddress, type BluetoothHost } from "./bluetooth.ts";

const HCI_TOOL = fileURLToPath(new URL("./bluetoothHci.py", import.meta.url));
const PAIR_TOOL = fileURLToPath(new URL("./bluetoothPair.py", import.meta.url));
const SOCKET_TOOL = fileURLToPath(new URL("./bluetoothSocket.py", import.meta.url));

type Protocol = "RFCOMM" | "L2CAP" | "SCO" | "PAGE" | "PAIR" | "DISCOVERY";

export class BluetoothPeer {
	#child: ChildProcessWithoutNullStreams;
	#lines: AsyncIterator<string>;
	#closed: Promise<void>;
	#error = "";
	#protocol: Protocol | undefined;
	#exchanged = false;

	private constructor(protocol: Protocol | undefined, args: string[]) {
		this.#protocol = protocol;
		this.#child = spawn("python3", args, { timeout: protocol ? 30000 : 60000 });
		this.#child.on("error", error => this.#error = error.message);
		this.#child.stdin.on("error", error => this.#error = error.message);
		this.#child.stderr.setEncoding("utf8").on("data", text => this.#error += text);
		this.#lines = createInterface({ input: this.#child.stdout })[Symbol.asyncIterator]();
		this.#closed = new Promise(resolve => this.#child.once("close", () => resolve()));
	}

	static async connectHci(transport: string) {
		const peer = new BluetoothPeer(undefined, [HCI_TOOL, transport]);
		try {
			if (await peer.#readLine() != "READY")
				throw new Error("Bluetooth HCI failed to start");
			return peer;
		} catch (error) {
			await peer.close();
			throw error;
		}
	}

	static async open(
		transport: BluetoothHost | BluetoothPeer,
		command: "BT_LISTEN" | "BT_PAGE" | "BT_DISCOVERABLE",
		argument: string
	) {
		if (!(transport instanceof BluetoothPeer) && process.platform != "linux")
			throw new Error("Bluetooth peer requires Linux Bluetooth sockets and Python 3");
		if (command == "BT_DISCOVERABLE")
			return BluetoothPeer.#startSocket(transport, "", "DISCOVERY", "");
		if (command == "BT_PAGE") {
			const [outcome, remote, ...extra] = argument.split(" ");
			if (extra.length || !remote || (outcome != "REJECT" && outcome != "DISCONNECT"))
				throw new Error("BT_PAGE requires REJECT or DISCONNECT and the peer address");
			validateAddress(remote);
			return BluetoothPeer.#startSocket(transport, remote, "PAGE", outcome);
		}
		const [protocol, remote, number, ...extra] = argument.split(" ");
		if (protocol != "RFCOMM" && protocol != "L2CAP" && protocol != "SCO")
			throw new Error("Invalid Bluetooth transport");
		if (!remote)
			throw new Error(`${command} requires the peer address`);
		validateAddress(remote);
		if (extra.length || !number || !/^[0-9]+$/.test(number))
			throw new Error("BT_LISTEN requires a numeric channel");
		const channel = Number(number);
		if (protocol == "SCO" && channel != 0)
			throw new Error("SCO has no channel number");
		if (protocol == "RFCOMM" && (channel < 1 || channel > 30))
			throw new Error("RFCOMM channel must be 1..30");
		if (protocol == "L2CAP" && (channel < 0x1001 || channel > 0xFFFF || (channel & 0x0101) != 1))
			throw new Error("L2CAP requires a dynamic PSM");
		return BluetoothPeer.#startSocket(transport, remote, protocol, number);
	}

	static async #startSocket(
		transport: BluetoothHost | BluetoothPeer,
		remote: string,
		protocol: Protocol,
		parameter: string
	) {
		if (transport instanceof BluetoothPeer) {
			transport.#child.stdin.write(JSON.stringify([remote, protocol, parameter]) + "\n");
			const address = await transport.#readLine();
			transport.#protocol = protocol;
			return { peer: transport, host: bluetoothHost(address) };
		}
		const server = new BluetoothPeer(protocol, [SOCKET_TOOL, transport.address, remote, protocol, parameter]);
		try {
			if (await server.#readLine() != "READY")
				throw new Error("Bluetooth socket failed to start");
			return { peer: server, host: transport };
		} catch (error) {
			server.#child.kill();
			await server.#closed;
			throw error;
		}
	}

	static async pairing(adapter: string) {
		const peer = new BluetoothPeer("PAIR", [PAIR_TOOL, adapter]);
		try {
			const address = await peer.#readLine();
			validateAddress(address);
			return { peer, address: Buffer.from(address.replaceAll(":", ""), "hex").reverse() };
		} catch (error) {
			peer.#child.kill();
			await peer.#closed;
			throw error;
		}
	}

	async preparePairing() {
		if (this.#protocol != "DISCOVERY")
			throw new Error("Bluetooth peer already active");
		this.#child.stdin.write("ADDRESS\n");
		const host = bluetoothHost(await this.#readLine());
		this.#protocol = "PAIR";
		return host.hci;
	}

	async startPairing() {
		if (this.#protocol != "PAIR")
			throw new Error("BT_PIN requires BT_PAIR");
		this.#child.stdin.write("PAIR\n");
		const pin = await this.#readLine();
		if (!/^[0-9]{6}$/.test(pin))
			throw new Error(this.#error.trim() || "Invalid temporary PIN");
		return Buffer.from(pin);
	}

	async #readLine(): Promise<string> {
		const line = await this.#lines.next();
		if (line.done) {
			await this.#closed;
			throw new Error(this.#error.trim() || "Bluetooth socket closed");
		}
		return line.value;
	}

	async waitAcl(state: "CONNECTED" | "DISCONNECTED", remote: string) {
		if (this.#protocol != "DISCOVERY")
			throw new Error("BT_ACL requires a discoverable HCI peer");
		this.#child.stdin.write(`ACL ${state} ${remote}\n`);
		if (await this.#readLine() != state)
			throw new Error(`Bluetooth ACL to ${remote} did not reach ${state}`);
	}

	async checkRemote(report: string) {
		if (this.#protocol != "DISCOVERY")
			throw new Error("BT_REMOTE requires a discoverable HCI peer");
		this.#child.stdin.write("REMOTE\n");
		const expected = await this.#readLine();
		if (report != expected)
			throw new Error(`Remote HCI properties differ: expected ${expected}, received ${report}`);
	}

	async checkSco() {
		if (this.#protocol != "SCO" || await this.#readLine() != "AUDIO")
			throw new Error("No SCO audio received from the phone");
	}

	async exchange(data: Buffer, size: number, expected: Buffer) {
		if (this.#protocol != "RFCOMM" && this.#protocol != "L2CAP")
			throw new Error("BT_EXCHANGE requires a listener");
		if (this.#protocol == "RFCOMM" && size != data.length)
			throw new Error("RFCOMM requires a single stream");
		if (this.#protocol == "L2CAP" && size > 672)
			throw new Error("L2CAP SDU exceeds 672 bytes");
		const packets: string[] = [];
		for (let offset = 0; offset < data.length; offset += size)
			packets.push(data.subarray(offset, offset + size).toString("hex"));
		this.#child.stdin.write(packets.join(" ") + "\n");
		const reply = Buffer.from(await this.#readLine(), "hex");
		if (!reply.equals(expected)) {
			const offset = expected.findIndex((value, i) => value != reply[i]);
			throw new Error(`Bluetooth reply mismatch at byte ${offset < 0 ? expected.length : offset}`);
		}
		this.#exchanged = true;
	}

	async close() {
		if (this.#protocol == "PAIR") {
			this.#child.stdin.end();
			await this.#closed;
			if (await this.#readLine() != "PAIRED")
				throw new Error(this.#error.trim() || "BlueZ did not confirm pairing");
			if (this.#child.exitCode != 0 || await this.#readLine() != "REMOVED")
				throw new Error(this.#error.trim() || "Failed to clean up temporary Bluetooth pairing");
		} else if (this.#exchanged) {
			this.#child.stdin.end();
			await this.#closed;
			if (this.#child.exitCode != 0)
				throw new Error(this.#error.trim() || "Bluetooth data transfer failed");
		} else if (this.#protocol == "PAGE") {
			await this.#closed;
			if (this.#child.exitCode != 0)
				throw new Error(this.#error.trim() || "Bluetooth page failed");
		} else {
			this.#child.kill();
			await this.#closed;
		}
	}
}
