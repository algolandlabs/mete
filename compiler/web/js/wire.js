	// Values that cross as bytes (the format of std.web.wire).
	const shown = (x) => x === undefined ? "nothing" : x === null ? "null"
		: Array.isArray(x) || ArrayBuffer.isView(x) ? `an array of ${x.length}`
		: typeof x === "string" ? JSON.stringify(x) : typeof x === "object" ? "an object"
		: typeof x === "function" ? "a function" : String(x);
	const bad = (at, want, got) => {
		throw new TypeError(`${at}: expected ${want}, got ${shown(got)}`);
	};
	const wireOut = () => {
		let buf = new Uint8Array(64), view = new DataView(buf.buffer), n = 0;
		// The place of the next `k` bytes. It may move `buf` and `view`:
		// take the place first, then use them.
		const room = (k) => {
			if (n + k > buf.length) {
				const grown = new Uint8Array(Math.max(buf.length * 2, n + k));
				grown.set(buf);
				buf = grown;
				view = new DataView(buf.buffer);
			}
			n += k;
			return n - k;
		};
		const w = {
			u8(x) { const p = room(1); view.setUint8(p, x); },
			count(x) { const p = room(4); view.setUint32(p, x, true); },
			int(x, bytes, at) {
				if (typeof x !== "number" || !Number.isInteger(x)) bad(at, "an integer", x);
				const p = room(bytes);
				if (bytes === 1) view.setInt8(p, x);
				else if (bytes === 2) view.setInt16(p, x, true);
				else view.setInt32(p, x, true);
			},
			big(x, at) {
				if (typeof x !== "bigint" && !(typeof x === "number" && Number.isInteger(x))) bad(at, "an integer or a BigInt", x);
				const p = room(8);
				view.setBigInt64(p, BigInt.asIntN(64, BigInt(x)), true);
			},
			float(x, bytes, at) {
				if (typeof x !== "number") bad(at, "a number", x);
				const p = room(bytes);
				if (bytes === 4) view.setFloat32(p, x, true);
				else view.setFloat64(p, x, true);
			},
			bool(x, at) {
				if (typeof x !== "boolean") bad(at, "a boolean", x);
				w.u8(x ? 1 : 0);
			},
			char(x, at) {
				if (typeof x !== "string" || [...x].length !== 1) bad(at, "a string of one character", x);
				w.count(x.codePointAt(0));
			},
			str(x, at) {
				if (typeof x !== "string") bad(at, "a string", x);
				const b = enc.encode(x);
				w.count(b.length);
				const p = room(b.length);
				buf.set(b, p);
			},
			// The number of items of an array argument (a JavaScript array or a typed array).
			items(x, at) {
				if (!Array.isArray(x) && !ArrayBuffer.isView(x)) bad(at, "an array", x);
				return x.length;
			},
			done: () => buf.subarray(0, n),
		};
		return w;
	};
	const wireIn = (bytes) => {
		const view = new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
		let at = 0;
		// The place of the next `k` bytes, which are then behind.
		const step = (k) => (at += k) - k;
		return {
			i8: () => view.getInt8(step(1)),
			u8: () => view.getUint8(step(1)),
			i16: () => view.getInt16(step(2), true),
			u16: () => view.getUint16(step(2), true),
			i32: () => view.getInt32(step(4), true),
			u32: () => view.getUint32(step(4), true),
			i64: () => view.getBigInt64(step(8), true),
			u64: () => view.getBigUint64(step(8), true),
			f32: () => view.getFloat32(step(4), true),
			f64: () => view.getFloat64(step(8), true),
			count: () => view.getUint32(step(4), true),
			str() {
				const n = view.getUint32(step(4), true), p = step(n);
				return dec.decode(bytes.subarray(p, p + n));
			},
			// `n` numbers as their typed array (a copy, so it is aligned).
			typed(Kind, n) {
				const size = n * Kind.BYTES_PER_ELEMENT, p = step(size);
				return new Kind(bytes.slice(p, p + size).buffer);
			},
		};
	};
	// A handle (`mem.Box[T]`): an object that names a value kept in
	// the module. `free()` (or `using`) frees it at once; a handle that is
	// forgotten is freed when JavaScript collects it.
	const forgotten = new FinalizationRegistry(([free, ptr]) => free(ptr));
	class Handle {
		#free;
		constructor(ptr, free) {
			this.ptr = ptr;
			this.#free = free;
			forgotten.register(this, [free, ptr], this);
		}
		free() {
			const ptr = this.release();
			if (ptr !== 0) this.#free(ptr);
		}
		// The module took the value over (an `own` parameter): nothing to free.
		release() {
			const ptr = this.ptr;
			this.ptr = 0;
			forgotten.unregister(this);
			return ptr;
		}
		[Symbol.dispose]() {
			this.free();
		}
	}
	// An error an export gave back (`E!T`), thrown: `name` is the variant's
	// name, `error` the error type's, and the variant's fields are its own.
	class MeteError extends Error {
		constructor(type, e) {
			super(`${type}.${e.tag}`);
			Object.assign(this, e);
			delete this.tag;
			this.name = e.tag;
			this.error = type;
		}
	}
	// A Mete function JavaScript holds, called: as `viaBytes`, with the
	// address of the box it lives in.
	const callBytes = (f, addr, bytes) => {
		const [p, n] = arrayIn(bytes, Uint8Array);
		try {
			return arrayOut(f(addr, p, n), Uint8Array);
		} finally {
			if (p) ex.mete_free(p);
		}
	};
	const callBytesAsync = async (f, addr, bytes) => {
		const [p, n] = arrayIn(bytes, Uint8Array);
		try {
			return arrayOut(await f(addr, p, n), Uint8Array);
		} finally {
			if (p) ex.mete_free(p);
		}
	};
	// The Promises the module may wait for, by number:
	// the outcome of each is bytes, a byte 1 and the value or 0 and the
	// message of what it was rejected with (a value of the wrong shape is a
	// rejection too).
	const promises = new Map();
	let promisedSoFar = 0;
	const failed = (e) => {
		const w = wireOut();
		w.u8(0);
		w.str(String(e?.message ?? e), "");
		return w.done();
	};
	const promise = (v, put) => {
		const id = ++promisedSoFar;
		// Settled or not, a rejection here is taken up by `settled`.
		const outcome = Promise.resolve(v);
		outcome.then(undefined, () => {});
		promises.set(id, [outcome, put]);
		return id;
	};
	// What `wait()` gets: a Promise is waited for once. The outcome is
	// written when the wait ends, in the frame of the call that waited
	// (a JavaScript value it gives belongs to that call).
	const settled = async (id) => {
		const waiting = jsFrame;
		const entry = promises.get(id);
		promises.delete(id);
		if (entry === undefined) return failed("this Promise was waited for before");
		const [outcome, put] = entry;
		try {
			const x = await outcome;
			jsFrame = waiting;
			const w = wireOut();
			w.u8(1);
			put(w, x);
			return w.done();
		} catch (e) {
			jsFrame = waiting;
			return failed(e);
		}
	};
	// The JavaScript functions the module may call while an export runs,
	// by the number each was lent under.
	const calling = new Map();
	let lentSoFar = 0;
	const lend = (lent, f, at, args, result) => {
		if (typeof f !== "function") bad(at, "a function", f);
		const id = ++lentSoFar;
		const call = fromJs(f);
		calling.set(id, (bytes) => {
			const out = call(...args(wireIn(bytes)));
			const w = wireOut();
			result(w, out);
			return w.done();
		});
		lent.push(id);
		return id;
	};
	// The same for an export that waits: it gives a Promise.
	const viaBytesAsync = async (f, bytes) => {
		const [p, n] = arrayIn(bytes, Uint8Array);
		try {
			return arrayOut(await f(p, n), Uint8Array);
		} finally {
			if (p) ex.mete_free(p);
		}
	};
	// Calls a wrapper: the argument bytes in, the result's bytes out.
	const viaBytes = (f, bytes) => {
		const [p, n] = arrayIn(bytes, Uint8Array);
		try {
			return arrayOut(f(p, n), Uint8Array);
		} finally {
			if (p) ex.mete_free(p);
		}
	};
