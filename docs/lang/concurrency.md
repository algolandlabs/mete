# Concurrency {#concurrency}

Level: advanced. Read first: [memory](#memory), [errors](#errors), [functions as values](#functions.values).

Concurrency adds no syntax. It is two standard library modules built on
closures and ownership:

| Module | Gives | For |
|---|---|---|
| `std.par` | `map`, `each`, `sum`, `reduce` | data-parallel loops: no tasks or locks visible |
| `std.task` | `spawn`, `join`, `Channel`, `scope`, `Shared`, `Mutex`, `Atomic`, … | tasks that talk to each other |

`std.par` is written with `std.task`, in plain Mete
([below](#concurrency.writing-par)). Any package can do the same.

What runs underneath depends on the profile (`mete.toml` or `--profile`):

| Profile | `task.spawn` | `task.thread` | I/O | Use |
|---|---|---|---|---|
| `bare` | compile error | compile error | none | drivers, kernels |
| `app` (default) | OS thread pool | OS thread | blocking calls | CLI, science, desktop |
| `server` | green threads | OS thread | event loop (io_uring / kqueue / IOCP) | 100k+ connections |

The same source works in `app` and `server`; only the runtime changes.

## Parallel loops: std.par {#concurrency.par}

`std.par` is safe by construction: `map` builds a new array, `each` hands
every call its own element. Work is split across all cores.

| Call | Gives |
|---|---|
| `par.map(xs, f)` | a new `[..]U`, in the order of `xs` |
| `par.each(xs, f)` | changes `xs` in place, one element per call (`f` takes `mut T`) |
| `par.sum(xs)` | the sum |
| `par.reduce(xs, f)` | `xs` folded with `f` |

Small inputs run on one thread automatically. The named argument `grain`
tunes how small a piece of work gets before it stops being split.

```mete
const par := @import("std").par
const math := @import("std").math

fn main() {
	let mut xs: [..]f64
	for i in 0..1000 {
		xs.append(i as f64)
	}
	let ys := par.map(xs, fn(x: f64) -> f64 { x * 2.0 })
	print(ys[999])                  // 1998.0
	print(par.sum(ys))              // 999000.0
	let biggest := par.reduce(ys, fn(a: f64, b: f64) -> f64 { math.max(a, b) })
	print(biggest)                  // 1998.0

	let mut zs := ys.clone()
	par.each(zs, fn(z: mut f64) { z += 1.0 })
	print(zs[0])                    // 1.0

	let ws := par.map(xs, fn(x: f64) -> f64 { x + 1.0 }, grain: 256)
	print(ws[10])                   // 11.0
}
```

## Tasks {#concurrency.spawn}

`task.spawn(f)` runs the closure `f` on another task and gives a
`task.Handle[T]`. The closure is kept, so the values it uses are moved
into it: no data races by design. `h.join()` waits for the task and
gives its result.

The task owns those values but only **reads** them, as every closure does: it
neither changes them nor moves them on.

| The task should | Write |
|---|---|
| change a list it got | `let mut mine := data.clone()` in it |
| fill something | a `let mut` of its own, given as the result |
| use up values that cannot be copied (handles, files) | a [`Channel`](#concurrency.channel) of them: `for h in ch` gives each |
| change what others see | a [`Mutex`](#concurrency.shared), or a task of `task.scope` |

```mete
const task := @import("std").task

fn main() -> ! {
	let mut data: [..]f64
	for i in 0..1000 {
		data.append(i as f64)
	}
	let h := task.spawn(fn() -> f64 {
		let mut s := 0.0
		for x in data {             // `data` now belongs to this task
			s += x
		}
		s
	})
	// data.append(1.0)             // ERROR: `data` was moved into a task
	let s := try h.join()
	print(s)                        // 499500.0
}
```

`task.join_all(handles)` joins an array of tasks. It takes the array
because a `Handle` is joined once, so a `for` over the handles cannot join
them. It gives the results in the handles' order, or the first panic in
that order once every task has ended.

```mete
const task := @import("std").task

fn main() -> ! {
	let mut hs: [..]task.Handle[i64] = []
	for i in 0..4 {
		hs.append(task.spawn(fn() -> i64 { i * i }))
	}
	print(try task.join_all(hs))    // [0, 1, 4, 9]
}
```

### Panics in tasks {#concurrency.panic}

A panic ends only the task it happens in, after its frames have been
unwound: owned values are dropped and `defer`s run (see
[errors](#errors)). `join` then gives `task.Panicked(msg)`, so one bad
request cannot bring a server down. A panic in `main`'s own task still
ends the program.

```mete
const task := @import("std").task

fn main() {
	let bad := task.spawn(fn() -> i64 { panic("boom") })
	match bad.join() {
		ok(v) => print("got {v}")
		Panicked(msg) => print("task failed: {msg}")   // task failed: boom
	}
}
```

`task.catch(f)` is the same boundary without a task: it calls `f` here
and gives its result, or `Panicked(msg)` when `f` panicked; the task goes
on. A server can answer that one request with an error page. It is not
for control flow: errors are values. Under `panic = "abort"` (see
profiles) nothing unwinds, so nothing is caught.

```mete
const task := @import("std").task

fn risky(n: i64) -> i64 {
	if n > 2 {
		panic("too big: {n}")
	}
	n * 10
}

fn main() {
	for n in [1, 3] {
		match task.catch(fn() -> i64 { risky(n) }) {
			ok(v) => print("ok {v}")
			Panicked(msg) => print("caught: {msg}")
		}
	}
	print("main goes on")           // main goes on
}
```

When the report of a spawned task's panic (`panic: msg  at file:line`) is
printed:

- in `--dev`, when the panic happens;
- in `--release`, by the `join`: a panic taken as `Panicked(msg)` is not
  printed, and one that no `join` took is printed when the program ends;
- a panic in a `task.scope` task is printed as before: the scope panics
  with it.

### Stack size {#concurrency.stack}

Every task has 8 MB of stack, a thread's and a green one alike (only the
pages a task touches cost memory). A recursion that reaches the end of it
panics with `stack overflow in task`. `join` reports it like any panic,
and in `main` it ends the program.

Unlike other panics it does not unwind: the task's `defer`s do not run,
what it owned is not dropped (the stack is spent), and `task.catch` does
not catch it. Under `panic = "abort"` it is not caught either.

```mete
const task := @import("std").task

fn forever(n: i64) -> i64 {
	let mut buf: [8]i64
	buf[0] = n
	if n < 0 {
		return buf[0]
	}
	forever(n + 1) + buf[0]
}

fn main() {
	let deep := task.spawn(fn() -> i64 { forever(0) })
	match deep.join() {
		ok(v) => print("got {v}")
		Panicked(msg) => print("task failed: {msg}")   // task failed: stack overflow in task
	}
	// print(forever(0))            // PANIC: stack overflow in task
}
```

The size cannot be chosen, and nothing tells how much is left: where the
depth comes from the input (a parser, an interpreter, a walk of a tree),
count it and give an error of your own at a limit.

- How much a call takes depends on its function: all its variables have their
  place at once, those of every arm of a `match` too. A big `match` that calls
  itself takes several KB a level, more in `--dev` than in `--release`. Move
  the arms with variables into functions of their own.
- Find the limit by trying in `--dev`, and take half of it. An interpreter
  with three such functions a level goes 1000 to 2000 levels deep.
- Without a limit: keep the work in a `[..]T` of your own and loop.

### Threads and blocking calls {#concurrency.thread}

- `task.thread(f)` runs `f` on its own OS thread: for GUI loops, blocking
  C libraries and audio.
- `task.set_thread_stack(bytes)` gives OS threads started from then on a
  larger stack than the usual 8 MB, for work that calls itself deeply:
  `task.set_thread_stack(1 << 30)`, then `task.thread(f).join()`.
- `task.blocking(f)` runs a blocking call off the green scheduler and
  parks the calling task until it returns. In `app` it is a plain call.
- `main` always runs on the process's main thread.

### Context per task {#concurrency.context}

`context.allocator` set in one task is never seen by another. Unscoped
tasks (`spawn`, `thread`) start with the default allocator, because they
may outlive the block that set one. Scoped tasks (`task.scope`,
`std.par`) start with their parent's, so an arena around `par.map` is used
by every worker.

## Channels {#concurrency.channel}

`task.Channel[T].new(capacity: n)` makes a channel; without `capacity`
a `send` waits until a `recv` takes the value. A Channel is a handle:
copying it gives another end of the same channel, so many tasks can use
it. `send` moves the value to the receiver: no copy, and the sender can
no longer touch it. `recv` gives `?T`: `none` once the channel is closed
and empty. A `for` over a channel runs until it is closed. Sending on a
closed channel panics.

```mete
const task := @import("std").task

fn main() {
	let jobs := task.Channel[i64].new(capacity: 8)
	let results := task.Channel[i64].new(capacity: 8)
	for w in 0..2 {
		task.spawn(fn() {
			for n in jobs {         // until `jobs` is closed
				results.send(n * n)
			}
		})
	}
	// The jobs come from a task of their own, so `main` reads results
	// while they are sent: sending all of them first could stop everything
	// once both channels are full.
	task.spawn(fn() {
		for n in 0..10 {
			jobs.send(n)
		}
		jobs.close()
	})
	let mut sum := 0
	for _ in 0..10 {
		let v := results.recv() else break
		sum += v
	}
	print(sum)                      // 285
}
```

For one channel and a time limit:

| Call | Gives |
|---|---|
| `ch.recv_timeout(ns)` | `?T`: `none` when the time passed, or the channel is closed and empty |
| `ch.send_timeout(v, ns)` | `bool`: false when there was no room in time; `v` is then dropped |
| `ch.try_recv()` | `?T`, never waits |
| `ch.try_send(v)` | `bool`, never waits; false when another sender was faster, and `v` is dropped |

A channel without capacity has room while a task waits for its value, in
`recv`, `recv_timeout` or a `select`. `try_send` on a closed channel
panics, as `send` does.

```mete
const task := @import("std").task

fn main() {
	let ch := task.Channel[i64].new(capacity: 1)
	print(ch.recv_timeout(1_000_000))   // none
	print(ch.send_timeout(3, 1_000_000))    // true
	print(ch.try_send(4))           // false
	print(ch.try_recv())            // 3
	ch.close()
	print(ch.recv())                // none
	// ch.send(5)                   // PANIC: send on a closed channel
}
```

### Waiting on several channels {#concurrency.select}

`task.select(cases, timeout_ns: t)` waits on several channels at once (Go's
`select`). The cases are `ch.ready()`, ready when the channel has a value
or is closed, and `ch.room()`, ready when a send would go through at once
(a free slot; for a channel without capacity, a `recv` waiting) or the
channel is closed. It gives the index of the first ready case, or -1 when
`timeout_ns` passed first. `timeout_ns: 0` does not wait (a `default`);
the default, -1, waits as long as it takes.

`select` only waits. The value is taken afterwards with `try_recv` or
sent with `try_send`, which may fail when another task was faster.

```mete
const task := @import("std").task

fn main() {
	let jobs := task.Channel[i64].new(capacity: 4)
	let quit := task.Channel[str].new(capacity: 1)
	print(task.select([jobs.ready(), quit.ready()], timeout_ns: 0))    // -1
	jobs.send(7)
	match task.select([jobs.ready(), quit.ready()]) {
		0 => if let job := jobs.try_recv() {
			print("job {job}")      // job 7
		}
		1 => return
		_ => print("tick")
	}
	let out := task.Channel[i64].new(capacity: 1)
	match task.select([quit.ready(), out.room()]) {
		0 => return
		_ => print(out.try_send(1)) // true
	}
}
```

## Scoped tasks {#concurrency.scope}

`task.scope(f)` calls `f` with a `task.Scope`; tasks started with
`sc.spawn` inside it all end before `scope` returns. Because of that,
these tasks may read local views instead of taking ownership (structured
concurrency).

```mete
const task := @import("std").task

fn sum_of(xs: []f64) -> f64 {
	let mut s := 0.0
	for x in xs {
		s += x
	}
	s
}

fn main() {
	let mut big: [..]f64
	for i in 0..1000 {
		big.append(i as f64)
	}
	let mut left := 0.0
	let mut right := 0.0
	task.scope(fn(sc: task.Scope) {
		let a, b := big.split(len(big) / 2)     // two views, no copy
		sc.spawn(fn() { left = sum_of(a) })
		sc.spawn(fn() { right = sum_of(b) })
	})                                          // both done here
	print(left + right)             // 499500.0
	big.clear()                     // fine: the tasks are over
	print(len(big))                 // 0
}
```

### Why there are no data races {#concurrency.safety}

Safety comes from rules that already exist:

- A kept closure (`task.spawn`) moves what it uses.
- Views cannot be stored, so they cannot leak to a task.
- `task.scope` waits, so closures inside it may borrow views.
- A task of `task.scope` may change a variable that nothing else in the
  scope's block uses (one writer). A variable tasks read does not change
  in the block while they run. Changing a part of a variable (an item, a
  field, a map entry, `append`) is changing the variable.
- The scope's block itself may change a `let mut` variable of the code
  around it, under the same rule: not one a task changes, nor one a task
  that already started reads.
- `split_mut` gives non-overlapping `[]mut` views.

Two views taken by hand from one array are another matter: whether
`xs[0..5]` and `xs[3..8]` meet is not known when the program is compiled.
`--dev` looks when a task starts: a `[]mut` view that shares items with a view
or an array of a task started before in the scope (or a view or an array that
shares items with a `[]mut` view of one) panics. `--release` does not look.

```mete
const task := @import("std").task

fn double(xs: []mut i64) {
	for i in 0..len(xs) {
		xs[i] *= 2
	}
}

fn main() {
	let mut xs := [..][1, 2, 3, 4, 5, 6]
	let a: []mut i64 = xs[0..4]
	let b: []mut i64 = xs[3..6]
	let left, right := xs.split_mut(3)
	task.scope(fn(sc: task.Scope) {
		sc.spawn(fn() { double(left) })
		sc.spawn(fn() { double(right) })
		// sc.spawn(fn() { double(a) }); sc.spawn(fn() { double(b) })   // PANIC: shares items with a view or an array of another task
	})
	print(xs)                       // [2, 4, 6, 8, 10, 12]
}
```

What the scope's block itself does with a view while the tasks run is not
compared. Take the parts from `split_mut`, which cannot overlap. Any other
race needs raw pointers.

## Shared state {#concurrency.shared also=task.Shared,std.task.Shared,task.Guard,std.task.Guard}

Ownership has one owner. To share a value between tasks, use
`task.Shared[T]`: a handle with an atomic count. Shared data is read-only
unless it is a `Mutex` or an `Atomic`. A `Shared` is copied with an
explicit `.clone()`, so shared ownership stays visible; calls on the
handle reach the value inside.

A `Mutex`, an `Atomic` and the others of `std.task` are such handles
themselves: a copy is the same lock, so a `Mutex` alone may be used by many
tasks. Take `Shared` for a value that is only read, for a struct with several
locks in it, or where the `.clone()` should show the sharing.

- `task.Atomic[T].new(v)`: `add`, `load`; `T` is a whole number.
- `task.Mutex[T].new(v)`: `lock()` gives a `task.Guard[T]`, unlocked at
  the end of its block.

A guard is kept in a `let`: `m.lock().append(x)` and `len(m.lock())` are
E0071, for the lock would end nowhere you can see. The guard is used as the
value itself: `g[0]`, `len(g)`, `g.append(x)`, `for x in g`; for `==`, compare
a copy, `g.clone()`. A view of what the lock guards (`g[..]`) ends with the
guard, and at a `wait(g)`, which lets go of the lock: to use the items longer
is E0064. Take a `.clone()` out.

A lock is held to the end of the block its guard is in, and a task that locks
the same `Mutex` again waits for ever; nothing reports it. Put the guard in a
small block or a function of its own, and call nothing from there that may
lock: neither your handlers nor a client of your own server.

```mete
const task := @import("std").task

fn main() {
	let hits := task.Shared.new(task.Atomic[i64].new(0))
	let cache := task.Shared.new(task.Mutex[map[str]f64].new({}))
	task.scope(fn(sc: task.Scope) {
		for i in 0..8 {
			let my_hits := hits.clone()     // another handle, same counter
			let my_cache := cache.clone()
			sc.spawn(fn() {
				my_hits.add(1)
				let mut m := my_cache.lock()    // unlocked at end of block
				m["task {i}"] = i as f64
			})
		}
	})
	print(hits.load())              // 8
	let m := cache.lock()
	print(len(m))                   // 8
}
```

### More ways to wait {#concurrency.locks}

All of these are handles of `std.task` that copy like a `Mutex`:
`RwLock[T]` (many readers or one writer), `Condvar`, `Semaphore`,
`WaitGroup`, `Once`, `OnceCell[T]`.

`lock.write()` gives a `task.Guard[T]`, as `mutex.lock()` does.
`lock.read()` gives a `task.ReadGuard[T]`, which several tasks hold at
once, so nothing changes through it, whatever its `let` says.

```mete
const task := @import("std").task

fn main() {
	let cache := task.RwLock[map[str]f64].new({})
	{
		let mut w := cache.write()
		w["pi"] = 3.14
	}
	let r := cache.read()
	print(len(r))                   // 1
	// r["e"] = 2.71                // ERROR: cannot change a value through a `task.ReadGuard`
}
```

## I/O without async {#concurrency.io}

There is no `async` / `await`. Calls look blocking everywhere. In `app`
each call blocks a thread; in `server` the same call parks a green thread
and the event loop runs others. The code does not change between the two.
An echo server, one task per connection (not run here: it serves
forever):

```mete {.fragment}
const task := @import("std").task
const net := @import("std").net

fn serve(addr: str) -> ! {
	let listener := try net.listen(addr)
	for conn in listener {
		task.spawn(fn() { handle(conn) else {} })
	}
}

fn handle(conn: net.Conn) -> ! {
	let mut buf: [4096]u8
	while true {
		let n := try conn.read(buf)
		if n == 0 {
			break
		}
		try conn.write(buf[..n])    // echo back
	}
}

fn main() -> ! {
	try serve("0.0.0.0:8080")
}
```

## Profiles {#concurrency.profiles}

A profile is set in `mete.toml` (`profile = "server"`) and can be
overridden with `mete build --profile app`. In `bare`, any use of
`std.task` or `context.io` is a compile error that names the line that
needs it. The `sched` switch of a profile picks how green tasks are
scheduled: `throughput` (as Go) or `fair` (as BEAM). A program means the
same under both.

`str` buffers shared between tasks switch to an atomic count when they
first cross a task boundary; inside one task the count stays cheap.

## Writing a parallel library {#concurrency.writing-par}

`std.par` is plain Mete on top of `std.task`. This is `map`, in short:
split the input and the output in two halves, run one half on a new task
and the other on this one, recurse.

```mete
const task := @import("std").task
const mem := @import("std").mem

/// Applies `f` to every item, in parallel. Keeps the order.
pub fn my_map[T, U](xs: []T, f: fn(T) -> U, grain: i64 = 4096) -> [..]U {
	let mut out := mem.uninit_array[U](len(xs))     // every slot written below
	fill(xs, out, f, grain)
	out
}

fn fill[T, U](xs: []T, out: []mut U, f: fn(T) -> U, grain: i64) {
	if len(xs) <= grain {
		for i, x in xs {
			out[i] = f(x)
		}
		return
	}
	let mid := len(xs) / 2
	let x1, x2 := xs.split(mid)
	let o1, o2 := out.split_mut(mid)    // two non-overlapping []mut views
	task.scope(fn(sc: task.Scope) {
		sc.spawn(fn() { fill(x1, o1, f, grain) })
		fill(x2, o2, f, grain)
	})
}

fn main() {
	let ys := my_map([1, 2, 3, 4, 5], fn(x: i64) -> i64 { x * 10 }, grain: 2)
	print(ys)                       // [10, 20, 30, 40, 50]
}
```

## Edge cases {#concurrency.edges}

```mete
const task := @import("std").task

fn main() {
	let ch := task.Channel[i64].new(capacity: 2)
	ch.send(1)
	ch.send(2)
	ch.close()                                  // what is in it can still be read
	print(ch.recv())                            // 1
	print(ch.recv())                            // 2
	print(ch.recv())                            // none

	let h := task.spawn(fn() -> i64 { panic("lost") })
	let n := h.join() else |e| {
		print(e)                                // TaskError.Panicked(msg: "lost")
		-1
	}
	print(n)                                    // -1

	let names := [..]["a", "b", "c"]
	let mut sizes: [..]i64 = [0, 0, 0]
	task.scope(fn(sc: task.Scope) {             // waits for its tasks, so they may look at `names`
		sc.spawn(fn() { print(len(names)) })    // 3
	})
	sizes[0] = len(names)
	print(sizes[0])                             // 3
}
```

- A program ends when `main` ends: a task nobody joined is cut off.
- A handle that is not joined is not an error; its panic is printed, no more.
- `recv` of a channel that nobody sends to and nobody closes waits for ever:
  close a channel where the sending ends.
- `send` on a closed channel and a second `close` are panics, and so is a
  negative capacity. With `capacity: 0` a `send` waits for its `recv`.
- A lock is held to the end of the block of its `let`: a smaller block, a
  shorter lock. Taking a lock twice in one task waits for ever.

## Not here {#concurrency.not}

| Looked for | In Mete |
|---|---|
| `async`, `await`, futures | a plain call waits; `task.spawn` where something else should go on |
| `go f()` with a variable both use | the closure takes it: `.clone()` of a `task.Shared` first |
| stopping a task from outside | a channel or an `Atomic` it looks at; a time limit on what it waits for |
| thread-local variables | `context`, or a value the task owns |
| `volatile` | `std.atomic`, [`std.mmio`](#std-mmio) for a device |
