import { defineConfig } from "vitest/config";

export default defineConfig({
	test: {
		include: ["qemu/*.test.ts"],
		fileParallelism: false,
		reporters: ["verbose"],
		watch: false,
		testTimeout: 1_000_000,
		hookTimeout: 60_000,
	},
});
