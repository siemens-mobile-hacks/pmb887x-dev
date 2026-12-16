import { setTimeout as delay } from "node:timers/promises";

import { isRegistered } from "#lib/gprs.ts";
import { withModem } from "#lib/modem.ts";

const STANDBY_MS = 60_000;

await delay(STANDBY_MS);
console.log("HOST-CMD: ACCESSORY data-cable");
await withModem(async at => {
	if (!await isRegistered(at))
		throw new Error("the phone lost the network in standby");
});
