import { registerInNetwork } from "#lib/gprs.ts";
import { withModem } from "#lib/modem.ts";

await withModem(registerInNetwork);
