import { randomBytes, randomInt } from "node:crypto";
import { setTimeout as delay } from "node:timers/promises";

import { checkBlueZHost } from "./bluetooth.ts";
import { BluetoothCtl } from "./BluetoothCtl.ts";

const CONNECT_TIMEOUT_MS = 1500;

/* The phone takes a temporary address so that pairing leaves no trace of its real address in BlueZ. */
export class PairingPeer {
	#ctl: BluetoothCtl;
	#device: string;
	#pairing: Promise<void> | undefined;

	private constructor(ctl: BluetoothCtl, device: string) {
		this.#ctl = ctl;
		this.#device = device;
	}

	static async start(adapter: string) {
		checkBlueZHost();
		const device = ["02", ...randomBytes(5).toString("hex").toUpperCase().match(/../g)!].join(":");
		const ctl = await BluetoothCtl.start(adapter);
		const peer = new PairingPeer(ctl, device);
		if (await ctl.info(device)) {
			await ctl.close();
			throw new Error(`Temporary Bluetooth address ${device} already exists`);
		}
		return peer;
	}

	get address() {
		return Buffer.from(this.#device.replaceAll(":", ""), "hex").reverse();
	}

	async startPairing() {
		if (this.#pairing)
			throw new Error("BT_PIN repeated");
		const deadline = Date.now() + CONNECT_TIMEOUT_MS;
		let info = await this.#ctl.info(this.#device);
		while (!info?.includes("Connected: yes") && Date.now() < deadline) {
			await delay(50);
			info = await this.#ctl.info(this.#device);
		}
		if (!info?.includes("Connected: yes") || info.includes("Paired: yes") || info.includes("Trusted: yes"))
			throw new Error(`Temporary ACL link ${this.#device} unavailable`);
		const pin = String(randomInt(100000, 1000000));
		this.#pairing = this.#ctl.pair(this.#device, pin);
		this.#pairing.catch(() => undefined);
		return Buffer.from(pin);
	}

	async close() {
		try {
			await this.#pairing;
			const info = await this.#ctl.info(this.#device);
			if (!info?.includes("Paired: yes") || !info.includes("Bonded: yes"))
				throw new Error("BlueZ did not retain the temporary link key");
		} finally {
			await this.#ctl.remove(this.#device);
			const left = await this.#ctl.info(this.#device);
			await this.#ctl.close();
			if (left)
				throw new Error("Temporary Bluetooth device still present");
		}
	}
}
