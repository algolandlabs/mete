	let bytes = options.bytes;
	if (bytes === undefined) {
		const url = new URL(WASM, import.meta.url);
		if (typeof process !== "undefined" && process.versions?.node) {
			const { readFile } = await import("node:fs/promises");
			bytes = await readFile(options.path ?? url);
		} else {
			bytes = await (await fetch(options.path ?? url)).arrayBuffer();
		}
	}
	const { module, instance } = await WebAssembly.instantiate(bytes, imports);
	memory = instance.exports.memory;
