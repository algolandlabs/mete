	let left = () => {};
	// Every export is called through this: what leaves it is the error
	// JavaScript threw, or the panic as an `Error`, or itself.
	const guarded = (f) => (...args) => {
		const frame = jsEnter();
		// JavaScript waits for this call: its stack cannot be suspended.
		const outerGreen = current;
		current = 0;
		if (running++ === 0) {
			thrown = null;
			panicked = null;
		}
		try {
			return f(...args);
		} catch (e) {
			// The call's frames are unwound: the module runs on.
			left();
			if (thrown !== null) {
				const { error } = thrown;
				thrown = null;
				throw error;
			}
			if (e instanceof WebAssembly.Exception && panicked !== null) {
				const message = panicked;
				panicked = null;
				throw new Error(message);
			}
			throw e;
		} finally {
			running--;
			current = outerGreen;
			jsLeave(frame);
		}
	};
	// The WASI calls the runtime makes: output (lines to the console), the
	// clock, random bytes, exit; any other answers ENOSYS (52).
	const lines = ["", ""];
	const wasi = new Proxy({
		fd_write(fd, iov, n, written) {
			const v = new DataView(memory.buffer);
			let total = 0;
			for (let i = 0; i < n; i++) {
				const p = v.getUint32(iov + 8 * i, true), len = v.getUint32(iov + 8 * i + 4, true);
				const k = fd === 2 ? 1 : 0;
				lines[k] += text(p, len);
				total += len;
				let at;
				while ((at = lines[k].indexOf("\n")) >= 0) {
					(k ? console.error : console.log)(lines[k].slice(0, at));
					lines[k] = lines[k].slice(at + 1);
				}
			}
			v.setUint32(written, total, true);
			return 0;
		},
		clock_time_get(id, precision, out) {
			const ns = id === 0 ? BigInt(Date.now()) * 1000000n : BigInt(Math.round(performance.now() * 1e6));
			new DataView(memory.buffer).setBigUint64(out, ns, true);
			return 0;
		},
		random_get(p, n) {
			crypto.getRandomValues(new Uint8Array(memory.buffer, p, n));
			return 0;
		},
		proc_exit(code) {
			thrown ??= { error: new Error(`exit ${code}`) };
			throw thrown.error;
		},
	}, { get: (t, k) => t[k] ?? (() => 52) });
