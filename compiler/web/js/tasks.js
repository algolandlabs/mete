	// --- Stacks that can be suspended ---
	// A call that can wait runs on a stack of its own in the engine, but
	// the module's shadow stack (frames in its memory, under the one
	// global `__stack_pointer`) is shared: a call that went on while
	// another was suspended wrote over that one's frames. So each such
	// call gets a shadow stack of its own, a block of the module's
	// memory, and the pointer is put back whenever another stack runs:
	// by `onStack` around the call's first run, by `resumed` when it goes
	// on. `resumed` also gives the stack its table of JavaScript values
	// back.
	// A stack goes on from the event loop, where no call of the module is
	// running; when it is suspended again or ends, the event loop is back,
	// and the pointer has to be where it is then: at the top of the first
	// stack (`idle`). Left in the stack that just ran, the next call would
	// start in the middle of a stack another call may be given.
	// `current` is the stack that runs, as the runtime knows it (a task's
	// record); 0 on a stack that cannot be suspended: one
	// JavaScript called and waits for.
	// `__stack_limit` is the lowest address a frame may have: the module panics
	// before one goes below it, and the panic takes the spare bytes there. The
	// first stack has none (0): it ends where the memory does.
	const STACK = 128 * 1024, SPARE = 16 * 1024;
	let stackPointer = null, stackLimit = null, idle = 0, current = 0;
	const stackPool = [];
	const stackTake = () => stackPool.pop() ?? ex.mete_alloc(SPARE + STACK);
	const stackGive = (stack) => stackPool.push(stack);
	// Runs `call` as the stack `green` on the shadow stack `stack` until
	// it returns or is suspended; whoever called is on its own stack
	// again afterwards.
	const onStack = (stack, green, call) => {
		const outer = stackPointer.value, outerLimit = stackLimit.value, outerFrame = jsFrame, outerGreen = current, outerRunning = running;
		stackPointer.value = stack + SPARE + STACK;
		stackLimit.value = stack + SPARE;
		current = green;
		running++;
		try {
			return call();
		} finally {
			stackPointer.value = outer;
			stackLimit.value = outerLimit;
			jsFrame = outerFrame;
			current = outerGreen;
			// Absolute, not `running--`: a suspension inside went to idle.
			running = outerRunning;
		}
	};
	// The event loop is back: nothing of the module runs.
	const toIdle = () => {
		stackPointer.value = idle;
		stackLimit.value = 0;
		current = 0;
		running = 0;
	};
	// The module says that its running stack is about to be suspended,
	// and later that it goes on.
	const suspended = [], suspendedFree = [];
	let lastSuspended = 0;
	const suspending = () => {
		const token = suspendedFree.pop() ?? suspended.length;
		suspended[token] = { pointer: stackPointer.value, limit: stackLimit.value, frame: jsFrame, green: current };
		lastSuspended = token;
		// Nothing of the module runs between this and the suspension;
		// a first run is put back where its caller was by `onStack`.
		toIdle();
		return token;
	};
	const resumed = (token) => {
		const { pointer, limit, frame, green } = suspended[token];
		suspended[token] = null;
		suspendedFree.push(token);
		stackPointer.value = pointer;
		stackLimit.value = limit;
		jsFrame = frame;
		current = green;
		// Only the event loop resumes a stack: this is the one call running.
		running = 1;
	};
	// --- Tasks ---
	// A task (`task.spawn`, a scope's task) is a call of the module's
	// `mete_task_run` on a stack of its own, which the engine suspends
	// when the task waits and resumes when it is woken: the event loop is
	// the scheduler. The runtime says when.
	const NO_JSPI = "this module starts tasks or waits, which needs JavaScript Promise Integration (`WebAssembly.Suspending`); this engine has none";
	const suspends = (f) => typeof WebAssembly.Suspending === "function" ? new WebAssembly.Suspending(f) : () => {
		throw new Error(NO_JSPI);
	};
	let taskRun = null;
	// Per task: its shadow stack; per parked task: what wakes it.
	const taskStacks = new Map(), parked = new Map();
	// A task ended: its stack and its record go, once nothing runs on them.
	const taskGone = (green) => {
		const stack = taskStacks.get(green);
		taskStacks.delete(green);
		stackGive(stack);
		ex.mete_web_task_free(green);
	};
	const timers = new Map();
	let timerNext = 1;
	const tasks = {
		suspending,
		resumed,
		task_current: () => current,
		// Runs the task until it waits for the first time or ends.
		task_start: (green) => {
			if (taskRun === null) throw new Error(NO_JSPI);
			const stack = stackTake();
			taskStacks.set(green, stack);
			onStack(stack, green, () => taskRun(green)).then(
				() => {
					toIdle();
					taskGone(green);
				},
				// Not a panic (that ends in `task_end`): a trap, which
				// ends the program as it does anywhere else.
				(e) => setTimeout(() => {
					throw e;
				}),
			);
		},
		task_park: suspends((green) => new Promise((wake) => parked.set(green, wake))),
		task_unpark: (green) => {
			const wake = parked.get(green);
			parked.delete(green);
			wake();
		},
		// The end of a task that panicked: its stack is never resumed.
		task_end: suspends((green) => {
			suspended[lastSuspended] = null;
			suspendedFree.push(lastSuspended);
			queueMicrotask(() => taskGone(green));
			return new Promise(() => {});
		}),
		task_panic: (m, mn, l, ln) => console.error(`panic in a task: ${text(m, mn)} at ${text(l, ln)}`),
		timer_start: (timer, ms) => {
			const id = timerNext++;
			timers.set(id, setTimeout(() => {
				timers.delete(id);
				ex.mete_web_timer_fire(timer);
			}, ms));
			return id;
		},
		timer_stop: (id) => {
			clearTimeout(timers.get(id));
			timers.delete(id);
		},
	};
	// The same for an export that gives a Promise: what goes wrong
	// is the Promise's rejection.
	const guardedAsync = (f) => async (...args) => {
		const frame = jsEnter();
		const stack = stackTake();
		// The runtime's record of this stack: what parks and wakes it.
		// (It also has a task record of its own from here.)
		const green = ex.mete_web_task_root();
		try {
			let first;
			try {
				first = onStack(stack, green, () => f(...args));
			} finally {
				// The first run is over: the caller's record is back.
				ex.mete_web_task_root_left(green);
			}
			const result = await first;
			toIdle();
			stackGive(stack);
			ex.mete_web_task_free(green);
			return result;
		} catch (e) {
			toIdle();
			// What went wrong is reported, not the state of the stack.
			stackPool.push(stack);
			ex.mete_web_task_free(green);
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
			jsLeave(frame);
		}
	};
