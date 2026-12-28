	// std.web.js: the module reads and changes any
	// JavaScript value through these imports. Values are numbers in
	// `jsValues`; names and texts are UTF-8 bytes; argument lists are arrays
	// of value numbers in the module's memory.
	const jsArgs = (p, n) => Array.from(new Uint32Array(memory.buffer, p, n), jsVal);
	// A call that may throw: the error leaves the export (unwinding the
	// module), or, for a catching call, is kept as its message.
	let jsThrown = "";
	const jsAttempt = (catching, f) => {
		if (!catching) return jsRef(f());
		try {
			return jsRef(f());
		} catch (e) {
			jsThrown = String(e?.message ?? e);
			return 0xFFFFFFFF;
		}
	};
	// A Mete function as a JavaScript one: the module's `__web_js_invoke`
	// calls it with its arguments' numbers in a block; when JavaScript
	// forgets the function, the module lets go of it.
	const jsForgotten = new FinalizationRegistry((box) => ex.__web_js_drop(box));
	const jsFunction = (box) => {
		const f = (...list) => {
			const ids = list.map(jsRef);
			let p = 0;
			if (ids.length > 0) {
				p = ex.mete_alloc(ids.length * 4);
				new Uint32Array(memory.buffer, p, ids.length).set(ids);
			}
			return jsVal(ex.__web_js_invoke(box, p, ids.length));
		};
		jsForgotten.register(f, box);
		return f;
	};
	const jsScopes = [], jsScopeFree = [];
	const JS_KINDS = ["boolean", "number", "string", "object", "function", "bigint", "symbol"];
	const bridge = {
		js_get: (o, p, n) => jsRef(jsVal(o)[text(p, n)]),
		js_set: (o, p, n, v) => {
			jsVal(o)[text(p, n)] = jsVal(v);
		},
		js_index: (o, i) => jsRef(jsVal(o)[i]),
		js_set_index: (o, i, v) => {
			jsVal(o)[i] = jsVal(v);
		},
		js_call: (o, p, n, a, c, catching) => jsAttempt(catching, () => {
			const target = jsVal(o), name = text(p, n), method = target?.[name];
			if (typeof method !== "function") throw new TypeError(`${name} is not a function`);
			return method.apply(target, jsArgs(a, c));
		}),
		js_invoke: (f, a, c, catching) => jsAttempt(catching, () => jsVal(f)(...jsArgs(a, c))),
		js_new: (f, a, c, catching) => jsAttempt(catching, () => new (jsVal(f))(...jsArgs(a, c))),
		js_error: () => strBlock(jsThrown),
		js_text: (p, n) => jsRef(text(p, n)),
		js_number: (x) => jsRef(x),
		js_bigint: (x) => jsRef(x),
		js_bytes: (p, n) => jsRef(new Uint8Array(memory.buffer.slice(p, p + n))),
		js_object: () => jsRef({}),
		js_array: (a, c) => jsRef(jsArgs(a, c)),
		js_function: (box) => jsRef(jsFunction(box)),
		js_to_number: (v) => Number(jsVal(v)),
		js_to_bigint: (v) => {
			const x = jsVal(v);
			if (typeof x === "bigint") return BigInt.asIntN(64, x);
			const n = Math.trunc(Number(x));
			return Number.isFinite(n) ? BigInt.asIntN(64, BigInt(n)) : 0n;
		},
		js_to_text: (v) => strBlock(String(jsVal(v))),
		js_to_bytes: (v) => {
			const x = jsVal(v);
			const bytes = ArrayBuffer.isView(x) ? new Uint8Array(x.buffer, x.byteOffset, x.byteLength)
				: x instanceof ArrayBuffer ? new Uint8Array(x) : new Uint8Array(0);
			return arrayBlock(bytes, Uint8Array);
		},
		js_truthy: (v) => (jsVal(v) ? 1 : 0),
		js_kind: (v) => {
			const x = jsVal(v);
			return x === undefined ? 0 : x === null ? 1 : JS_KINDS.indexOf(typeof x) + 2;
		},
		js_same: (a, b) => (jsVal(a) === jsVal(b) ? 1 : 0),
		js_instance_of: (v, c) => (jsVal(v) instanceof jsVal(c) ? 1 : 0),
		js_keep: (v) => jsSlot(jsVal(v)),
		js_release: (v) => jsDrop(v),
		// `js.scope`: the values made inside
		// are a frame of their own, let go at once when it ends. A scope is
		// a number, not a stack entry: a stack that waits inside one takes
		// its frame along (`suspending` / `resumed`) while others run.
		js_scope_enter: () => {
			const id = jsScopeFree.pop() ?? jsScopes.length;
			jsScopes[id] = { outer: jsFrame, mine: [] };
			jsFrame = jsScopes[id].mine;
			return id;
		},
		js_scope_leave: (id) => {
			const { outer, mine } = jsScopes[id];
			jsScopes[id] = null;
			jsScopeFree.push(id);
			mine.forEach(jsDrop);
			jsFrame = outer;
		},
		// `v.wait()`: the value as a Promise whose outcome is a value's number.
		js_promise: (v) => promise(jsVal(v), (w, x) => w.count(jsRef(x))),
	};
