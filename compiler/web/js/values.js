	// JavaScript values the module holds (std.web.js), by number.
	// The first five are always there. A value got while a call of an
	// export runs belongs to that call (`jsFrame`) and is let go after it
	// returned: not at once but in a microtask, so the caller can still
	// read what the call gave back. `keep()` gives a number of no call.
	// A number is a place in `jsValues` (its low 20 bits) and the place's
	// age (the 12 bits above): a place is used again after its value went,
	// and a number kept from before must not name the new value.
	const FREED = Symbol("freed");
	const jsValues = [undefined, null, true, false, globalThis];
	const jsAges = [0, 0, 0, 0, 0];
	const jsFree = [];
	let jsFrame = [];
	// The values of arguments made before a call from outside: its frame.
	let jsPending = [];
	const jsSlot = (v) => {
		const place = jsFree.pop() ?? jsValues.length;
		if (place > 0xFFFFF) throw new Error("too many JavaScript values are held at once (more than 1048576)");
		jsValues[place] = v;
		jsAges[place] ??= 0;
		return ((jsAges[place] << 20) | place) >>> 0;
	};
	const jsRef = (v) => {
		if (v === undefined) return 0;
		if (v === null) return 1;
		if (v === true) return 2;
		if (v === false) return 3;
		const id = jsSlot(v);
		(running === 0 ? jsPending : jsFrame).push(id);
		return id;
	};
	const jsVal = (id) => {
		const place = id & 0xFFFFF, v = jsValues[place];
		if (v === FREED || place >= jsValues.length || jsAges[place] !== id >>> 20) {
			throw new Error("a JavaScript value was used after the call or `js.scope` that got it ended (`keep()` makes it last)");
		}
		return v;
	};
	const jsDrop = (id) => {
		const place = id & 0xFFFFF;
		if (place > 4 && place < jsValues.length && jsValues[place] !== FREED && jsAges[place] === id >>> 20) {
			jsValues[place] = FREED;
			jsAges[place] = (jsAges[place] + 1) & 0xFFF;
			jsFree.push(place);
		}
	};
	// A call begins: its frame (with the arguments' values when it comes
	// from outside); and ends: the frame's values go.
	const jsEnter = () => {
		const outer = jsFrame;
		jsFrame = running === 0 ? jsPending : [];
		if (running === 0) jsPending = [];
		return [outer, jsFrame];
	};
	const jsLeave = ([outer, mine]) => {
		if (jsFrame === mine) jsFrame = outer;
		if (mine.length > 0) queueMicrotask(() => mine.forEach(jsDrop));
	};
