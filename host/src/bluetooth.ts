import { execFile } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";
import { promisify } from "node:util";


const run = promisify(execFile);
const ADAPTER = "org.bluez.Adapter1";
const ADDRESS = /^(?:[0-9a-f]{2}:){5}[0-9a-f]{2}$/i;

/* PSM of the bare-metal L2CAP tests (unit/bt/l2cap.h). */
export const L2CAP_TEST_PSM = 0x10F1;

export type BluetoothHost = {
	address: string;
	hci: Buffer;
	adapter?: string;
	restore?: () => Promise<void>;
};

/* The host peer drives BlueZ and PipeWire tools, which exist only on Linux. */
export function checkBlueZHost() {
	if (process.platform != "linux")
		throw new Error("Bluetooth host commands need Linux with BlueZ and PipeWire");
}

export function validateAddress(address: string) {
	if (!ADDRESS.test(address))
		throw new Error("Expected a Bluetooth address in XX:XX:XX:XX:XX:XX format");
}

export function bluetoothHost(address: string): BluetoothHost {
	validateAddress(address);
	return { address: address.toUpperCase(), hci: Buffer.from(address.replaceAll(":", ""), "hex").reverse() };
}

async function setAdapterFlag(path: string, flag: "Powered" | "Discoverable", enabled: boolean) {
	await run("busctl", [
		"--system", "set-property", "org.bluez", path, ADAPTER, flag, "b", String(enabled),
	], { timeout: 1500 });
}

export async function makeBluetoothDiscoverable(): Promise<BluetoothHost> {
	if (process.env.BT_HOST_ADDRESS)
		return bluetoothHost(process.env.BT_HOST_ADDRESS);
	if (process.platform != "linux")
		throw new Error("Enable Bluetooth discovery on the host and set BT_HOST_ADDRESS");

	const vhci = process.env.PMB887X_BT_VHCI;
	const { stdout } = await run("busctl", ["--system", "--list", "tree", "org.bluez"], { timeout: 1500 });
	for (const path of stdout.split("\n")) {
		if (!/^\/org\/bluez\/hci[0-9]+$/.test(path))
			continue;
		const properties = await run("busctl", [
			"--system", "--json=short", "get-property", "org.bluez", path, ADAPTER,
			"Address", "Powered", "Discoverable",
		], { timeout: 1500 });
		const [address, powered, discoverable] = properties.stdout.trim().split("\n").map((line): unknown =>
			JSON.parse(line).data);
		if (typeof address != "string" || typeof powered != "boolean" || typeof discoverable != "boolean")
			throw new Error("Invalid BlueZ adapter properties");
		if (vhci && address.toUpperCase() != vhci.toUpperCase())
			continue;
		if (!powered && !vhci)
			continue;
		if (!powered)
			await setAdapterFlag(path, "Powered", true);

		const host = { ...bluetoothHost(address), adapter: path.slice("/org/bluez/".length) };
		if (discoverable)
			return host;
		try {
			await setAdapterFlag(path, "Discoverable", true);
		} catch (error) {
			await setAdapterFlag(path, "Discoverable", false);
			throw error;
		}
		return { ...host, restore: () => setAdapterFlag(path, "Discoverable", false) };
	}
	throw new Error("BT_DISCOVERABLE requires a powered Bluetooth adapter");
}

export async function checkBluetoothRemote({ address, adapter: device }: BluetoothHost, report: string) {
	const args = device ? ["-a", device] : ["-a"];
	const { stdout } = await run("hciconfig", args, { timeout: 1500, env: { ...process.env, LC_ALL: "C" } });
	const adapter = stdout.split(/(?=^hci\d+:)/m).find(block => block.includes(`BD Address: ${address} `));
	if (!adapter)
		throw new Error(`No HCI device for ${address}`);

	const version = adapter.match(/LMP Version: .*?\((0x[\da-f]+)\)\s+Subversion: (0x[\da-f]+)/i);
	const manufacturer = adapter.match(/Manufacturer: .*\((\d+)\)/)?.[1];
	const features = adapter.match(/Features:\s+((?:0x[\da-f]{2}\s+){8})/i)?.[1];
	const name = adapter.match(/^\s*Name: '(.*)'$/m)?.[1];
	if (!version || !manufacturer || !features || !name)
		throw new Error(`Incomplete hciconfig output for ${address}`);
	const expected = [
		Number(version[1]), manufacturer, Number(version[2]),
		features.trim().replaceAll(/0x|\s/g, "").toLowerCase(), Buffer.from(name).toString("hex"),
	].join(" ");
	if (report != expected)
		throw new Error(`Remote LMP version, features or name mismatch: expected ${expected}, received ${report}`);
}

export async function waitBluetoothAcl(host: BluetoothHost, argument: string) {
	const [state, remote, ...extra] = argument.split(" ");
	if (extra.length || !remote || (state != "CONNECTED" && state != "DISCONNECTED"))
		throw new Error("BT_ACL requires a link state and address");
	validateAddress(remote);

	if (!host.adapter) {
		const { stdout } = await run("hcitool", ["dev"], { timeout: 1500 });
		for (const line of stdout.split("\n")) {
			const [adapter, address] = line.trim().split(/\s+/);
			if (adapter && address?.toUpperCase() == host.address) {
				host.adapter = adapter;
				break;
			}
		}
		if (!host.adapter)
			throw new Error(`No active BlueZ adapter with address ${host.address}`);
	}

	const deadline = performance.now() + (state == "CONNECTED" ? 3000 : 25000);
	do {
		const { stdout } = await run("hcitool", ["-i", host.adapter, "con"], { timeout: 1500 });
		const connected = stdout.toUpperCase().includes("ACL " + remote.toUpperCase() + " ");
		if (connected == (state == "CONNECTED"))
			return;
		await delay(100);
	} while (performance.now() < deadline);
	throw new Error(`Bluetooth ACL to ${remote} did not reach ${state}`);
}
