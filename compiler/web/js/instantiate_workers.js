	const panicLeft = left;
	left = () => {
		instance.exports.mete_worker_broke();
		panicLeft();
	};
	// The workers of `std.par`: each has the module, an instance of its own and
	// this memory. A page may share memory only when it is isolated (the headers
	// `Cross-Origin-Opener-Policy: same-origin` and
	// `Cross-Origin-Embedder-Policy: require-corp`); without, or with
	// `workers: 0`, everything runs on this thread.
	const isNode = typeof process !== "undefined" && Boolean(process.versions?.node);
	let workers = options.workers;
	if (workers === undefined) {
		const cores = isNode ? (await import("node:os")).availableParallelism() : navigator.hardwareConcurrency ?? 1;
		workers = Math.max(cores - 1, 0);
	}
	if (workers > 0 && globalThis.crossOriginIsolated === false) {
		console.warn(`${WASM}: the page is not cross-origin isolated, so \`std.par\` has no workers and runs on one thread`);
		workers = 0;
	}
	if (workers > 0) {
		const Kind = isNode ? (await import("node:worker_threads")).Worker : Worker;
		// As large as the page's: an engine stops a worker that calls itself
		// too deeply before it is full.
		const STACK = 8 * 1024 * 1024, SPARE = 16 * 1024;
		const started = [];
		for (let i = 0; i < workers; i++) {
			const thread = instance.exports.mete_worker_new();
			const limit = instance.exports.mete_alloc(SPARE + STACK) + SPARE;
			const top = limit + STACK;
			started.push(new Promise((ready, fail) => {
				const worker = new Kind(options.worker ?? new URL(WORKER, import.meta.url), { type: "module" });
				const told = (m) => m === "ready" ? ready() : fail(new Error(m));
				if (isNode) {
					worker.on("message", told);
					worker.on("error", fail);
					// It does not keep the program from its end.
					worker.unref();
				} else {
					worker.onmessage = (e) => told(e.data);
					worker.onerror = (e) => fail(new Error(`${WORKER}: ${e.message ?? "the worker did not start"}`));
				}
				worker.postMessage({ module, memory, thread, top, limit, origin: performance.timeOrigin });
			}));
		}
		// (An unreferenced worker alone does not keep Node here.)
		const waiting = setInterval(() => {}, 1000);
		try {
			await Promise.all(started);
		} finally {
			clearInterval(waiting);
		}
	}
