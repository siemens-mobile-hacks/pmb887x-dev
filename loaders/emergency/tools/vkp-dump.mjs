import { readFileSync } from "node:fs";
import { createRequire } from "node:module";
import { pathToFileURL } from "node:url";

const hostRequire = createRequire(new URL("../../../host/package.json", import.meta.url));
const { vkpNormalize, vkpParse } = await import(pathToFileURL(hostRequire.resolve("@sie-js/vkp")).href);

const raw = readFileSync(process.argv[2]);
let text;
try {
	text = new TextDecoder("utf-8", { fatal: true }).decode(raw).replace(/\r\n?/g, "\n");
} catch {
	text = vkpNormalize(raw);
}

const patch = vkpParse(text, { allowEmptyOldData: true });
if (!patch.valid || patch.writes.length == 0) {
	console.log(`error ${patch.errors[0]?.loc?.line ?? 0}`);
} else {
	for (const write of patch.writes) {
		const address = (write.addr >>> 0).toString(16).padStart(8, "0");
		const old = write.old ? write.old.subarray(0, write.size).toString("hex") : "-";
		console.log(`${address} ${write.pragmas.undo ? 1 : 0} ${old} ${write.new.toString("hex")}`);
	}
}
