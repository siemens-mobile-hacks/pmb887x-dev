import { basename } from "node:path";
import { test as base } from "vitest";
import { DUMPS, Recovery, type Boot } from "./Recovery.ts";

export const model = process.env.RECOVERY_MODEL ?? "EL71";
export const image = process.env.RECOVERY_FULLFLASH || DUMPS + "/" + model + ".bin";
if (!["EL71", "E71", "S68"].includes(model))
	throw new Error(`Unsupported recovery model: ${model}`);

export const test = base.extend<{ phone: Recovery }>({
	phone: async ({ task }, use) => {
		const scenario = basename(task.file.filepath, ".test.ts");
		await Recovery.run(model, scenario, image, async phone => {
			await use(phone);
			if (task.result?.state == "fail")
				await phone.saveFailure();
		}, { usb: true });
	},
});

export function scenario(
	name: string,
	boot: () => Boot,
	check: (phone: Recovery) => Promise<void>,
	enabled = model == "EL71"
) {
	base.skipIf(!enabled)(name, async () => {
		await Recovery.run(model, name, image, check, boot());
	});
}
