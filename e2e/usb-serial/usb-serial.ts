import { withModem } from "#lib/modem.ts";

await withModem(async at => {
	const probe = await at.sendCommandNoResponse("AT");
	if (!probe.success)
		throw new Error(`AT: ${probe.status}`);
	const model = process.env.PMB887X_USB_MODEL;
	for (const command of ["ATI", "AT+CGMI", "AT+CGMM"]) {
		const response = await at.sendCommandNoPrefixAll(command);
		const text = response.lines.join(" ").trim();
		if (!response.success || !text || text == command)
			throw new Error(`${command}: ${response.status} ${text}`);
		if (command == "AT+CGMM" && model && text.toLowerCase() != model.toLowerCase())
			throw new Error(`Expected USB modem model ${model}, got ${text}`);
		console.log(`${command}: ${text}`);
	}
});
