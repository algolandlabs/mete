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
