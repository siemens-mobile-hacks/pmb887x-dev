import { execFile } from "node:child_process";
import { promisify } from "node:util";

const run = promisify(execFile);
const ADAPTER = "org.bluez.Adapter1";
const ADDRESS = /^(?:[0-9a-f]{2}:){5}[0-9a-f]{2}$/i;

export type BluetoothHost = {
	address: string;
	hci: Buffer;
	restore?: () => Promise<void>;
};

export function validateAddress(address: string) {
	if (!ADDRESS.test(address))
		throw new Error("Expected a Bluetooth address in XX:XX:XX:XX:XX:XX format");
}

function bluetoothHost(address: string): BluetoothHost {
	validateAddress(address);
	return { address: address.toUpperCase(), hci: Buffer.from(address.replaceAll(":", ""), "hex").reverse() };
}

async function setDiscoverable(path: string, enabled: boolean) {
	await run("busctl", [
		"--system", "set-property", "org.bluez", path, ADAPTER, "Discoverable", "b", String(enabled),
	], { timeout: 1500 });
}

export async function makeBluetoothDiscoverable(): Promise<BluetoothHost> {
	if (process.env.BT_HOST_ADDRESS)
		return bluetoothHost(process.env.BT_HOST_ADDRESS);
	if (process.platform != "linux")
		throw new Error("Enable Bluetooth discovery on the host and set BT_HOST_ADDRESS");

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
		if (!powered)
			continue;

		const host = bluetoothHost(address);
		if (discoverable)
			return host;
		try {
			await setDiscoverable(path, true);
		} catch (error) {
			await setDiscoverable(path, false);
			throw error;
		}
		return { ...host, restore: () => setDiscoverable(path, false) };
	}
	throw new Error("BT_DISCOVERABLE requires a powered Bluetooth adapter");
}

export async function checkBluetoothRemote(address: string, report: string) {
	const { stdout } = await run("hciconfig", ["-a"], { timeout: 1500, env: { ...process.env, LC_ALL: "C" } });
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
