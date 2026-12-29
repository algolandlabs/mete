const run = ({ module, memory, thread, top, limit, origin }, tell) => {
	let ex, thrown = null;
	const dec = new TextDecoder();
	const text = (p, n) => dec.decode(new Uint8Array(memory.buffer, p, n).slice());
WASI	// The module's other imports are functions of the page's thread: a call is a
	// panic of the piece. (`panic` tells of one, and who waits for the piece has it.)
	const imports = {};
	for (const { module: from, name, kind } of WebAssembly.Module.imports(module)) {
		imports[from] ??= {};
		imports[from][name] = kind === "memory" ? memory
			: from === "wasi_snapshot_preview1" ? wasi[name]
			: from === "mete" && name === "panic" ? () => {}
			: () => ex.mete_worker_refuse();
	}
	try {
		ex = new WebAssembly.Instance(module, imports).exports;
		ex.__stack_pointer.value = top;
		ex.__stack_limit.value = limit;
		ex.mete_worker_start(thread);
	} catch (e) {
		tell(String(e?.message ?? e));
		return;
	}
	tell("ready");
	try {
		ex.mete_worker_run();
	} catch (e) {
		// A trap: nothing of the module's that ran here goes on.
		console.error(e);
		ex.__stack_pointer.value = top;
		ex.__stack_limit.value = limit;
		ex.mete_worker_broke();
	}
};

if (typeof process !== "undefined" && process.versions?.node) {
	const { parentPort } = await import("node:worker_threads");
	parentPort.once("message", (m) => run(m, (x) => parentPort.postMessage(x)));
} else {
	self.onmessage = (e) => run(e.data, (x) => self.postMessage(x));
}
