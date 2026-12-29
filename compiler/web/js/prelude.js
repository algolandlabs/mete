// Defaults for imports a program often declares.
const DEFAULTS = {
	console_log: (text) => console.log(text),
	now_ms: () => performance.now(),
};

/** Loads and instantiates the module; returns its exported functions. */
export async function load(options = {}) {
	let memory, ex;
	const enc = new TextEncoder();
	const dec = new TextDecoder();
	// The bytes at `p` as a buffer of their own (the memory may be shared).
	const copy = (p, n) => new Uint8Array(memory.buffer, p, n).slice().buffer;
	const text = (p, n) => dec.decode(new Uint8Array(memory.buffer, p, n));
	// A string into the module: its UTF-8 bytes in memory from `mete_alloc`.
	const strIn = (s) => {
		const b = enc.encode(String(s));
		const p = ex.mete_alloc(b.length);
		new Uint8Array(memory.buffer, p, b.length).set(b);
		return [p, b.length];
	};
	// A typed array (or any array of numbers) into the module, copied.
	const arrayIn = (a, Kind) => {
		const items = a instanceof Kind ? a : Kind.from(a);
		const p = ex.mete_alloc(items.byteLength);
		new Kind(memory.buffer, p, items.length).set(items);
		return [p, items.length];
	};
	// A block `{ u32 count, u32, items }` the module gave: copied out, freed.
	const count = (p) => new DataView(memory.buffer).getUint32(p, true);
	const strOut = (p) => {
		const s = text(p + 8, count(p));
		ex.mete_free(p);
		return s;
	};
	const arrayOut = (p, Kind) => {
		const n = count(p);
		const items = new Kind(copy(p + 8, n * Kind.BYTES_PER_ELEMENT));
		ex.mete_free(p);
		return items;
	};
	// A string an import gives back: a block the module frees.
	const strBlock = (s) => {
		const b = enc.encode(s);
		const p = ex.mete_alloc(8 + b.length);
		new DataView(memory.buffer).setUint32(p, b.length, true);
		new Uint8Array(memory.buffer, p + 8, b.length).set(b);
		return p;
	};
	// An array of numbers an import gives back: a block the module frees.
	const arrayBlock = (a, Kind) => {
		const items = a instanceof Kind ? a : Kind.from(a);
		const p = ex.mete_alloc(8 + items.byteLength);
		new DataView(memory.buffer).setUint32(p, items.length, true);
		new Uint8Array(memory.buffer, p + 8, items.byteLength).set(new Uint8Array(items.buffer, items.byteOffset, items.byteLength));
		return p;
	};
	// A panic unwinds the module's frames (its `defer`s
	// run) as a WebAssembly exception; when it leaves an export it becomes
	// a JavaScript error with the message and place the module gave here.
	let panicked = null;
	const panic = (m, mn, l, ln) => {
		panicked = `panic: ${text(m, mn)} at ${text(l, ln)}`;
	};
	// An error JavaScript threw while the module ran (in an import, in a
	// function it was lent): it is kept, and an exception of the module's
	// own kind is thrown in its place, so the module's frames in between
	// are unwound as for a panic (their `defer`s run). The error leaves
	// the export as itself.
	let thrown = null;
	let tag = null;
	const mayCall = () => {};
	const fromJs = (f) => (...args) => {
		mayCall();
		try {
			return f(...args);
		} catch (e) {
			thrown ??= { error: e };
			throw tag === null ? e : new WebAssembly.Exception(tag, [0]);
		}
	};
	// How many calls of the module are running (one inside the other) on
	// the JavaScript stack: 0 only when the event loop is back. A stack
	// that goes on after a wait (`resumed`) is a call that runs again, so
	// the values it makes are its frame's, not the next outside call's
	// arguments.
	let running = 0;
