import { spawn } from "node:child_process";
import { setTimeout as delay } from "node:timers/promises";

import { checkBlueZHost, L2CAP_TEST_PSM } from "./bluetooth.ts";

const PAGE_TIMEOUT_MS = 10000;
const EXPECTED_ERRORS = {
	REJECT: "Connection refused (111)",
	DISCONNECT: "Connection reset by peer (104)",
};

export type PageOutcome = keyof typeof EXPECTED_ERRORS;

/* Pages the phone through an L2CAP connection that the phone ends at the ACL level. */
export class PagePeer {
	#outcome: PageOutcome;
	#output = "";
	#closed: Promise<number | null>;

	private constructor(adapter: string, remote: string, outcome: PageOutcome) {
		this.#outcome = outcome;
		const child = spawn("l2test", ["-n", "-i", adapter, "-P", String(L2CAP_TEST_PSM), remote]);
		child.stdout.setEncoding("utf8").on("data", (text: string) => this.#output += text);
		child.stderr.setEncoding("utf8").on("data", (text: string) => this.#output += text);
		this.#closed = Promise.race([
			new Promise<number | null>(resolve => child.once("close", resolve)),
			delay(PAGE_TIMEOUT_MS).then(() => {
				child.kill();
				return null;
			}),
		]);
	}

	static start(adapter: string, remote: string, outcome: PageOutcome) {
		checkBlueZHost();
		return new PagePeer(adapter, remote, outcome);
	}

	async close() {
		if (await this.#closed == null)
			throw new Error("Bluetooth page timed out");
		const expected = EXPECTED_ERRORS[this.#outcome];
		if (!this.#output.includes(`Can't connect: ${expected}`))
			throw new Error(`Bluetooth page did not end with ${expected}: ${this.#output.trim()}`);
	}
}
