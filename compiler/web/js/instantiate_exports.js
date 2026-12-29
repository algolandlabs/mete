	left = instance.exports.mete_panic_left;
	// A module without a frame that cleans up has no tag: nothing to unwind.
	tag = instance.exports.__cpp_exception ?? null;
	ex = {};
	for (const [name, value] of Object.entries(instance.exports)) {
		if (typeof value !== "function") continue;
		// The glue's own helpers are called as they are: they are not
		// calls of the program, and have no values of their own.
		if (name === "mete_alloc" || name === "mete_free" || name === "mete_panic_left" || name.startsWith("mete_web_") || name.startsWith("mete_worker_")) {
			ex[name] = value;
			continue;
		}
