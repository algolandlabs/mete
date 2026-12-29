# WebAssembly {#wasm}

Level: advanced. Read first: [profiles](#profiles), [functions](#functions).

Three [profiles](#profiles) target WebAssembly:

- `web`, for the browser and Node: no OS, nothing but what JavaScript
  gives the module. The module is its `export fn`s.
- `wasi`, for WASI runtimes (wasmtime, Node's `node:wasi`, a browser
  shim): an ordinary program with `main`, args, stdout and files.
- `wasip2`, for WASI 0.2 (wasmtime): the same as a
  [component](#wasm.wasip2), with the network.

They have one thread, unless a `web` module asks for
[workers](#wasm.workers), and a heap that grows the module's linear memory.
Pointers and `usize` are 32 bits (`@sizeOf(usize)` is 4); everything
else is as on the desktop.

All use the vector instructions of WebAssembly (`simd128`): a
`simd.Vec` is one register, and `--release` runs loops over arrays of
numbers several items at a time, as on the desktop.

Most of this page needs a WebAssembly build, a JavaScript engine or a
WASI runtime, so its blocks are only parsed here; what also runs on the
desktop is checked.

## The profiles {#wasm.profiles}

|  | `web` | `wasi` | `wasip2` |
|---|---|---|---|
| `target` | `wasm32-unknown-unknown` | `wasm32-wasip1` | `wasm32-wasip2` |
| `os` | none | wasi | wasi |
| `heap` | auto (grows linear memory) | auto (grows linear memory) | auto (grows linear memory) |
| `threads` | green (tasks on one thread) | green (tasks on one thread) | green (tasks on one thread) |
| `io` | none | blocking (through WASI) | event (a waiting task lets others run) |
| `panic` | js | trace | trace |
| `float` | hard | hard | hard |
| `entry` | exports | main | main |

- `panic = js`: a panic unwinds; when it leaves an export, JavaScript
  gets `Error("panic: ... at file:line:col")` ([panics](#wasm.panic)).
- `entry = exports`: no `main`; the module is its `export fn`s.

One project, two programs (`calc` for the browser and Node, `wc` for
WASI), both using a `stats.mete` that needs nothing from an OS:

```toml
[package]
name = "wasm_demo"
version = "0.1.0"

[[bin]]
name = "calc"
entry = "lib.mete"
profile = "web"

[[bin]]
name = "wc"
entry = "cli.mete"
profile = "wasi"

[wasm]
# JavaScript functions a `web` module calls are imported from this module
# object: `WebAssembly.instantiate(bytes, { env })`.
import_module = "env"
# What `mete run` / `mete test` run a WebAssembly program with: "wasmtime"
# or "node" (the default: wasmtime when it is installed, else Node).
# runner = "node"
```

`mete build` writes, next to each other:

| Profile | Files |
|---|---|
| `web` | `calc.wasm` (the module), `calc.js` (its JavaScript glue), `calc.d.ts` (the glue's TypeScript declarations) |
| `wasi` | `wc.wasm`: run it with `wasmtime wc.wasm -- args`, Node's `node:wasi`, or a browser shim |

`mete run` of a `wasi` program builds it and runs it in the runtime that
`[wasm] runner` names. `mete test` of a `web` or `wasi` project runs the
`test` blocks (and `bench` blocks) in Node, so tests need no browser.

`stats.mete` is plain Mete, the same code in every profile:

```mete
pub fn mean(xs: []f64) -> f64 {
	if len(xs) == 0 {
		return 0.0
	}
	let mut sum := 0.0
	for x in xs {
		sum += x
	}
	sum / len(xs) as f64
}

pub fn words(text: str) -> i64 {
	let mut n := 0
	let mut inside := false
	for b in text.bytes() {
		let space := b == ' ' or b == '\n' or b == '\t' or b == '\r'
		if not space and not inside {
			n += 1
		}
		inside = not space
	}
	n
}

fn main() {
	print(mean([1.0, 2.0, 6.0]))        // 3.0
	print(words("bir ikki\n uch"))      // 3
}
```

## WASI programs {#wasm.wasi}

A `wasi` program is an ordinary program with `main`: `os.args()`,
`os.env()`, `print` (stdout), `io.stderr()`, `std.fs` and the clock work
through WASI preview 1. What WASI does not offer (sockets, processes,
threads) is a compile error naming the profile.

Files are the ones the runtime grants (`wasmtime --dir .`); paths are as
the runtime presents them, and any other path is an error from `fs`.
`os.exit(code)` sets the WASI exit code. A panic that nothing catches
prints its message and place to stderr and exits with 101, after the
`defer`s, as on the desktop.

A word counter: the words of each file named, then the total; with no
files it reads stdin.

```mete {.fragment}
const std := @import("std")
const os := std.os
const fs := std.fs
const io := std.io
const stats := @import("stats.mete")

fn main() -> ! {
	let args := os.args()
	let mut total := 0
	if len(args) < 2 {
		let mut input := io.stdin()
		let text := try io.read_to_string(input)
		total = stats.words(text)
	}
	for i in 1..len(args) {
		let text := try fs.read_text(args[i])
		let n := stats.words(text)
		print("{n:8} {args[i]}")
		total += n
	}
	print("{total:8} total")
}
```

What a `wasi` program does not have. These need the `wasi` profile, so
they are not checked here:

```mete {.profile=wasi}
const net := @import("std").net
const task := @import("std").task

fn main() {
	// let l := net.listen("0.0.0.0:8080")   // ERROR: `std.net` is not in the `wasi` profile (WASI preview 1 has no sockets)
	// task.thread(fn() {})                  // ERROR: `task.thread` needs a thread of the system; the `wasi` profile has none
}
```

### Tasks {#wasm.wasi.tasks}

Tasks run in a `wasi` program on its one thread, in any runtime:
`task.spawn`, `join`, channels, `task.select`, `task.scope`,
`time.sleep`, locks. A started task runs once the one that started it
waits, and goes on until it waits itself; `main` waits as a task does.
Nothing takes a running task's turn, and a read of a file or of stdin
holds them all. When every task waits for another one, that is a panic:
"waiting for another task, but none can go on".

No runtime stops a stack for this, so the compiler does: a function that
may wait returns while its task waits and is called again to go on. It
keeps what it needs after the wait in memory, so its own loops are slower;
functions that cannot wait are as they are, and so is a program without
tasks. A task's stack in memory is 128 KB; one that needs more panics
([panics](#wasm.panic)). `std.par` runs in one piece.

```mete
const std := @import("std")
const task := std.task
const time := std.time

fn main() {
	let squares := task.Channel[i64].new()
	let _ := task.spawn(fn() {
		for i in 1..4 {
			time.sleep(time.Duration.millis(1))
			squares.send(i * i)
		}
		squares.close()
	})
	let mut got: [..]i64
	for n in squares {
		got.append(n)
	}
	print(got)                          // [1, 4, 9]
}
```

### Components: WASI 0.2 {#wasm.wasip2}

`mete build --profile wasip2` makes a component, the form of WASI 0.2
(preview 2), for the world `wasi:cli/command`. The program is written as for
`wasi`, and it has the network: `std.net`, `std.tls`, `std.http` and
`std.quic`, clients and servers.

```mete {.fragment}
const http := @import("std").http

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/", fn(req: http.Request) -> http.Response { http.Response.text("salom") })
	let server := try http.Server.listen("127.0.0.1:8080", app, http.ServerOptions{})
	server.run()
}
```

```sh
mete run --profile wasip2 server.mete
mete build --profile wasip2 server.mete -o server
wasmtime run -S inherit-network=y,allow-ip-name-lookup=y server.wasm
```

The runtime decides what a program may do: without these two flags it has no
network and no names. `mete run` gives them, and the current folder, `/` and the
environment, as for `wasi`. Node does not run components, so `mete run` and
`mete test` need wasmtime here.

The compiler writes the component itself: no adapter and no other tool. It
imports only the interfaces the program uses.

What differs from `wasi`:

- a task that waits for a socket or for stdin lets the others run;
- names are looked up by the runtime (`std.net.lookup_host`, `connect` by name);
  other records (`lookup_mx`, `lookup_txt`) are asked of a DNS server, as
  elsewhere;
- the exit code is 0 or 1: WASI 0.2 has no other, so a panic is 1 and not 101,
  and `std.os.exit(3)` is 1.

What WASI 0.2 does not have, and is an error when asked for: Unix sockets,
broadcast, multicast and several listeners on one port. A listener on `[::]`
takes IPv6 only, and `set_nodelay` changes nothing.

## Web modules {#wasm.web}

A `web` module has no `main`; its `export fn`s are the WebAssembly
exports, under their own names. A `main` in a `web` program is a
warning: nothing calls it.

The glue `calc.js` is an ES module with `load(options?)`, which
instantiates `calc.wasm` (fetched next to it; in Node,
`await load({ path: "calc.wasm" })`) and returns one function per
export:

```js
import { load } from "./calc.js"
const calc = await load()
calc.add(2, 40)                           // 42
calc.fib(50n)                             // 12586269025n  (i64 is BigInt)
calc.greet("Ali")                         // "Salom, Ali!"
calc.mean(new Float64Array([1, 2, 6]))    // 3
calc.squares(4)                           // Float64Array [0, 1, 4, 9]
```

```mete {.fragment}
const stats := @import("stats.mete")

export fn add(a: i32, b: i32) -> i32 {
	a + b
}

export fn fib(n: i64) -> i64 {
	if n < 2 { n } else { fib(n - 1) + fib(n - 2) }
}

export fn greet(name: str) -> str {
	"Salom, {name}!"
}

export fn mean(xs: []f64) -> f64 {
	stats.mean(xs)
}

export fn squares(n: i64) -> [..]f64 {
	let mut out: [..]f64
	for i in 0..n {
		out.append((i * i) as f64)
	}
	out
}
```

### Names in the module {#wasm.names}

A `--dev` module keeps the names of its functions, so a stack trace in
the browser reads `histogram`, `mete_panic_index`. A `--release` module
has none but its exports' (a tenth of a small module was names): a trace
there reads `wasm-function[55]`.

### Values that cross {#wasm.values}

Values cross like this:

| Mete | JavaScript |
|---|---|
| `i8`..`i32`, `u8`..`u32` | number |
| `i64`, `u64` | BigInt |
| `f32`, `f64` | number |
| `bool` | boolean |
| `char` | string (one character) |
| `str` | string (UTF-8, copied in and out) |
| `[]T`, `[..]T`, `[N]T` | of numbers: the typed array of `T`; of anything else in this table: an array |
| struct | object with the fields' names |
| `(A, B)` | array of exactly its items |
| enum without data | string, the variant's name |
| enum with data | object: `tag` is the variant's name, the variant's fields are its other properties |
| `?T` | the value or `null` |
| `map[K]V` | `Map` (in: a `Map`, or an object when `K` is `str`) |
| `E!T` (a result) | the value, or the error thrown: an `Error` whose `name` is the variant's name and `error` the error type's, with the variant's fields as properties |

Everything is copied, in and out: JavaScript never holds Mete memory,
and a change JavaScript makes to an object it got does not reach the
module. Any other type in a `web` export is a compile error. An argument
of the wrong shape is a `TypeError` that names the place
(`s.at.y: expected a number, got "2"`), thrown before the module is
called.

An export with only numbers, `bool`, `str` and arrays of numbers is
called directly; one with any other type goes through a second function
the compiler writes, which takes and gives the values as bytes
(`std.web.wire`). The glue hides the difference.

```js
calc.mid({x: 0, y: 0}, {x: 2, y: 4})      // {x: 1, y: 2}
calc.bounds([])                           // null
calc.warmer("Green")                      // "Red"
calc.divmod([17n, 5n])                    // [3n, 2n]
calc.area({tag: "Rect", w: 2, h: 3})      // 6
calc.count(["a", "b", "a"])               // Map {"a" => 2n, "b" => 1n}
calc.total({a: 1, b: 2})                  // 3n
calc.parse("4x")                          // throws: e.name == "BadDigit", e.pos == 1n, e.error == "ParseError"
calc.mid({x: 0}, {x: 2, y: 4})            // throws TypeError("a.y: expected a number, got nothing")
```

```mete {.fragment}
struct Point {
	x: f64
	y: f64
}

enum Color {
	Red
	Green
	Blue
}

enum Figure {
	Dot
	Circle(r: f64)
	Rect(w: f64, h: f64)
}

error ParseError {
	Empty
	BadDigit(pos: i64, found: char)
}

export fn mid(a: Point, b: Point) -> Point {
	Point{x: (a.x + b.x) / 2.0, y: (a.y + b.y) / 2.0}
}

export fn warmer(c: Color) -> Color {
	match c {
		Blue => Color.Green
		_ => Color.Red
	}
}

export fn divmod(pair: (i64, i64)) -> (i64, i64) {
	(pair.0 / pair.1, pair.0 % pair.1)
}

export fn area(f: Figure) -> f64 {
	match f {
		Dot => 0.0
		Circle(r) => 3.0 * r * r
		Rect(w, h) => w * h
	}
}

export fn total(amounts: map[str]i64) -> i64 {
	let mut sum := 0
	for _, n in amounts {
		sum += n
	}
	sum
}

export fn parse(text: str) -> ParseError!i64 {
	if len(text) == 0 {
		return ParseError.Empty
	}
	let mut n := 0
	for i, c in text {
		if c < '0' or c > '9' {
			return ParseError.BadDigit(i, c)
		}
		n = n * 10 + (c as i64 - '0' as i64)
	}
	n
}
```

What a `web` module does not have, and what cannot cross. These need
the `web` profile, so they are not checked here:

```mete {.profile=web}
const fs := @import("std").fs
const task := @import("std").task

struct Point {
	x: f64
}

// export fn read(path: str) -> str { fs.read_text(path) else "" }   // ERROR: `std.fs` needs `io`; the `web` profile has none
// export fn work() { task.thread(fn() {}) }   // ERROR: `task.thread` needs a thread of the system; the `web` profile has none
// export fn raw(p: *Point) -> i64 { 0 }   // ERROR: a `web` export takes and gives numbers, `bool`, `char`, `str`, structs, tuples, enums, `?T`, maps, arrays of these, `mem.Box[T]` handles and functions
// extern fn handler() -> fn(i64)     // ERROR: a `web` import takes and gives numbers, `bool`, `char`, `str`, structs, tuples, enums, `?T`, maps, arrays of these, `mem.Box[T]` handles and functions
// fn main() { }                      // WARNING: `main` is not called in the `web` profile (entry = exports)
```

### TypeScript declarations {#wasm.dts}

Next to `calc.js` the build writes `calc.d.ts`, the same API for
TypeScript and for editors: an `interface` per struct, a union of names
per enum without data, a union of `{ tag: ... }` objects per enum with
data, an `interface` per handle (told apart by a brand, so a `Tally` is
not taken where a `World` is expected), the error types as they are
thrown, and `load()` with every export's parameters and result. A 64-bit
integer is `bigint`; as an argument `bigint | number`, since the glue
takes both.

### Handles {#wasm.handles}

A `mem.Box[T]` written in an export's signature (by itself, in `?T` or
in an array) does not cross as a copy: it is a handle. The value stays
in the module and JavaScript gets an object of a class named after `T`
that names it.

Given back to an export, a parameter `t: mem.Box[T]` looks at the value,
`t: mut mem.Box[T]` changes it and `t: own mem.Box[T]` takes it, after
which the handle is used up. `t.free()` frees a handle at once, and so
does the end of a `using` block; a handle JavaScript forgets is freed
when its garbage collector finds it. A handle that was freed or used
up, or one of another class, is an error before the module is called. A
box inside a struct, an enum or a map does not cross: those are copied,
and a copy cannot own the box too.

```mete {.fragment}
const mem := @import("std").mem

struct Tally {
	counts: map[str]i64
	words: i64
}

export fn tally_new() -> mem.Box[Tally] {
	let mut none_yet: map[str]i64
	mem.Box.new(Tally{counts: none_yet, words: 0})
}

export fn tally_add(t: mut mem.Box[Tally], word: str) {
	t.counts[word] = (t.counts.get(word) else 0) + 1
	t.words += 1
}

export fn tally_finish(t: own mem.Box[Tally]) -> map[str]i64 {
	t.counts.clone()
}
```

```js
const t = calc.tally_new()
calc.tally_add(t, "a"); calc.tally_add(t, "a")
calc.tally_finish(t)                      // Map {"a" => 2n}; `t` is used up
```

An export named after the type, whose first parameter is the handle, is a
method of the handle's class too: `tally_add` is `add` of a `Tally`, and
an `HttpDoc` has the exports that start with `http_doc_`. The names that
every handle has (`free`, `release`, `ptr`, `constructor`) and `then` make
no method.

```js
const t = calc.tally_new()
t.add("a"); t.add("a")                    // calc.tally_add(t, "a"), twice
t.finish()                                // Map {"a" => 2n}; `t` is used up
```

## Calling JavaScript {#wasm.imports}

A body-less `extern fn` in a `web` program is a WebAssembly import from
the module named by `[wasm] import_module` (`"env"`), under its own
name. `load({ env: {...} })` supplies them; the glue has defaults for
`console_log` (`console.log`) and `now_ms` (`performance.now`).

Imports take and give the values exports do ([values](#wasm.values),
[handles](#wasm.handles)): the glue calls the function with them and
copies its result back, checked like an export's argument.

```mete {.fragment}
extern fn console_log(text: str)
extern fn now_ms() -> f64

export fn greet(name: str) -> str {
	console_log("greeting {name}")
	"Salom, {name}!"
}
```

### Functions {#wasm.functions}

A function crosses too, written out as `fn(A) -> R` in the signature:

- An export's parameter is a JavaScript function, lent for that call:
  the module may call it while the export runs. Kept and called later,
  it is an error: "a JavaScript function was called after its export
  returned". A `throw` inside it unwinds the module like a panic and
  leaves the export as that JavaScript error.
- An export's result and an import's parameter are Mete functions
  JavaScript keeps: a JavaScript function that calls into the module,
  with `free()`; forgotten, it is freed by the garbage collector, as a
  handle is. An import cannot give a function back.
- JavaScript keeps the function, so the import takes it as an
  `own fn(...)` does: a closure written in the call keeps its own copy of
  what it uses, and one that only borrows (held in a variable, or a
  plain `fn` parameter) is refused. To keep the function it was lent, an
  export takes it with `own` too.

A function's own parameters and result are values that are copied or
handles, not functions. An export may be called while another export
or an import is running.

```mete {.fragment}
const mem := @import("std").mem

extern fn repeat(times: i64, step: fn(i64))

export fn map_each(xs: []f64, f: fn(f64) -> f64) -> [..]f64 {
	let mut out: [..]f64
	for x in xs {
		out.append(f(x))
	}
	out
}

export fn scaler(k: f64) -> fn(f64) -> f64 {
	fn(x: f64) -> f64 { x * k }
}

export fn every(times: i64, note: own fn(i64)) {
	repeat(times, fn(i: i64) {
		note(i * i)
	})
}

struct Later {
	f: fn(f64) -> f64
}

export fn later_new(f: own fn(f64) -> f64) -> mem.Box[Later] {
	mem.Box.new(Later{f: f})
}
```

Calling a lent JavaScript function after its export returned needs
JavaScript, so it is not checked here:

```mete {.skip}
export fn later_call(l: mem.Box[Later], x: f64) -> f64 {
	let f := l.f
	f(x)                                      // PANIC: a JavaScript function was called after its export returned (JavaScript: an `Error` with that message)
}
```

### Promises {#wasm.promises}

A JavaScript Promise is a value, `web.Promise[T]` (`std.web`). An import
gives one (the glue takes a Promise, or a plain value as one already
settled), and `p.wait()` is where the module stops until JavaScript
settled it. `wait()` gives `web.JsError!T`: the value, or
`JsError.Thrown(message)` when the Promise was rejected. Several
Promises started before the first `wait()` run together. A Promise is
waited for once.

An export that can reach a `wait()` gives JavaScript a Promise
(`await calc.shout_both(...)`). The compiler finds those exports by what
they call (a call through a function value or an interface counts, in a
module that waits at all); the others stay as they are. A panic in such
an export rejects its Promise. Waiting needs JavaScript Promise
Integration in the engine (Node, Chrome); where it is missing, `load()`
of a module that waits fails and says so.

```mete {.fragment}
const web := @import("std").web

extern fn upper_later(text: str) -> web.Promise[str]

export fn shout_both(a: str, b: str) -> str {
	let first := upper_later(a)
	let second := upper_later(b)
	let x := first.wait() else |e| {
		return "failed: {e}"
	}
	let y := second.wait() else "?"
	"{x} {y}"
}
```

### Any JavaScript value {#wasm.js}

`std.web.js` is the general way to JavaScript. A `js.Value` names any
JavaScript value; the module reads and sets its properties (`v.get`,
`v.set`), calls its methods (`v.call`), calls it or makes an object
with it (`v.invoke`, `v.new`), and turns it into a Mete value
(`v.as_f64`, `v.as_str`, ...). `js.global(name)` is where it starts
(`document`, `Math`); `js.text`, `js.number`, `js.object`, `js.array`
and `js.function(f)` make values, the last a JavaScript function that
calls a Mete one. In a signature a `js.Value` crosses as the JavaScript
value itself. The typed modules of `std.web` are written in Mete on it.

A value got while an export, or a function JavaScript calls, runs lasts
until that call returned; `v.keep()` gives one that lasts until
`v.release()`. Using a value after it went is an error that says so. A
call that runs long (a game loop around `timer.next_frame()`) puts the
work of each turn in `js.scope(fn() { ... })`: the values made inside,
waits included, go when the scope ends; kept ones stay. A `throw` in
JavaScript during `call` unwinds the module; `try_call` gives it as
`web.JsError` instead.

```mete {.fragment}
const js := @import("std").web.js

export fn largest(xs: []f64) -> f64 {
	let mut args: [..]js.Value
	for x in xs {
		args.append(js.number(x))
	}
	js.global("Math").call("max", args).as_f64()
}
```

### The page {#wasm.std-web}

The typed modules of `std.web`:

- `std.web.dom` is the page: `dom.get(id)`, `dom.query(css)` and
  `dom.query_all(css)` find elements (`?Element`: none when there is no
  such element), `dom.create(tag)` makes one. An `Element` reads and
  sets its text, attributes, classes, inline styles and form value, and
  moves in the tree (`append`, `remove`, `parent`, `children`, ...).
  `el.on(event, handler)` listens for good; `el.listen(event, handler)`
  gives a `Listener` to `remove()`. The handler is an
  `own fn(dom.Event)`: it is called long after the call that gave it
  returned. An `Element` lasts as its `js.Value` does: `el.keep()` for
  one held in a struct. What the module does not have is reached with
  `el.js()`.
- `std.web.http` is `fetch` with the names of the desktop client
  (`std.http`): `http.get(url)`, `http.post_json(url, doc)`, a `Client`
  with headers for every request, a timeout and the browser's
  `credentials` / `redirect` / `cache` settings. A `Reply` has `code`,
  `headers`, `body`, `ok()`, `text()`, `json()`. A request waits where
  it is written and gives `ClientError!Reply`: `BadUrl`, `Timeout`,
  `Failed` (the network, or the browser's rules), `BadResponse`. A
  status such as 404 is a reply, not an error. `http.start(url)` and
  `client.start(...)` give a `Pending` without waiting; its `wait()` is
  the reply, so requests run together.
- `std.web.timer`: `timer.after(ms, f)`, `timer.every(ms, f)` and
  `timer.frame(f)` (before the next paint) call an `own fn` later and
  give a `Timer` to `cancel()`; `timer.sleep(ms)` and
  `timer.next_frame()` wait.
- `std.web.canvas` draws on a `<canvas>` (the browser's 2D context):
  `canvas.get(id)` and `canvas.of(element)` give a `?Canvas` (none when
  it is no canvas), `canvas.create(w, h)` a new one off screen. A
  `Canvas` has the context's colours and line settings (`set_fill`,
  `set_stroke`, gradients), rectangles, paths (`move_to`, `line_to`,
  `arc`, ... then `fill` / `stroke`), text, transforms, pictures
  (`canvas.Image.load(url)` waits) and pixels as RGBA bytes (`pixels`,
  `put_pixels`). Numbers are `f64` in the canvas's own pixels, angles
  radians, colours CSS text. It lasts as a `js.Value` does: `keep()` for
  one held between calls.
- `std.web.storage`: `storage.local()` and `storage.session()`, text
  under keys; `get` gives `?str`, `set` says whether the browser kept
  it.
- `std.web.console`: `log`, `info`, `debug`, `warn`, `err`. A `web`
  module has no `print`.
- `std.web.location`: the address and its parts, `param(name)` of the
  query; `push` / `replace` change the address without loading a page,
  `on_change(f)` is called for back, forward and a new fragment;
  `navigate`, `redirect` and `reload` load a page.

### Shared state {#wasm.state}

`web.State[T]` is where a value lives that event handlers and timers
share and change: a closure cannot change what it captured, and a kept
closure has its own copy. `web.State.new(v)` makes one; `s.get()` is a
copy of the value now, `s.set(v)` puts another in its place,
`s.update(fn(v: mut T) { ... })` changes it where it is. A `State`
copies as a `Channel` does: every copy, the one a closure took too, is
the same state. It is for the page's one thread and does not wait.

```mete
const web := @import("std").web

fn main() {
	let count := web.State.new(0)
	let other := count
	count.update(fn(n: mut i64) { n += 1 })
	print(other.get())                  // 1
	other.set(5)
	print(count.get())                  // 5
	// count.update(fn(n: mut i64) { n += count.get() })   // PANIC: State.get: called inside this state's own `update`
}
```

In a page it is used from event handlers:

```mete {.fragment}
let count := web.State.new(0)
button.on("click", fn(e: dom.Event) {
	count.update(fn(n: mut i64) { n += 1 })
	label.set_text("{count.get()}")
})
```

### Tasks {#wasm.tasks}

Tasks run in a `web` module on the one thread WebAssembly has
(`threads = green`): `task.spawn`, `join`, channels, `task.select`,
`task.scope`, `time.sleep`, locks. A task runs until it waits; the
page's event loop then runs what is ready: another task, a timer, an
event. Nothing takes a running task's turn, so a task that computes for
long holds the page.

An export that may wait for a task or for time (a channel's `send` or
`recv`, `join`, the end of a scope, `task.select`, `sleep`) gives
JavaScript a Promise, as one that waits for a Promise does; so does a
function of the module that JavaScript holds. A lock alone does not: it
waits only when a task holds it across a wait of its own.

A call of an export that gives a Promise is a task of its own: its
`context` is its own (an allocator set for a block is not what the calls
that run while it waits see), and so is the temp allocator's memory,
which ends with the call. A call of an export that gives no Promise runs
as the module's first task does.

A function JavaScript calls for its own use and waits for (an event
handler, a timer's function: `js.function`), and an export that gives
no Promise, cannot wait; a task they start can.

A panic in a task is the task's: `join` gets it, and the console says
"panic in a task: ..."; a scope's task that panicked makes its scope
panic. `task.thread` and `task.blocking` need a thread of the system
and are compile errors; `std.par` runs in one piece. A task's stack is
128 KB.

```mete {.fragment}
export fn refresh() {                  // returns at once
	task.spawn(fn() {                  // the task goes on
		let reply := http.get("/api/items") else return
		show(reply)
	})
}
```

Waiting in a function JavaScript waits for needs a page, so it is not
checked here:

```mete {.skip}
button.on("click", fn(e: dom.Event) {
	time.sleep(second)                 // PANIC: waiting here is not possible: JavaScript called this function and waits for it to return (wait in a task: `task.spawn`)
})
```

### Workers: `std.par` on every core {#wasm.workers}

`std.par` and the element-wise operations of large `nd` arrays run on web
workers in a profile that says so:

```toml
[profile.parallel]
base = "web"
threads = "workers"
```

```mete {.fragment}
const par := @import("std").par

export fn energy(xs: []f64) -> f64 {
	par.sum(par.map(xs, fn(x: f64) -> f64 { x * x }))
}
```

The build writes `NAME.worker.js` too. `load()` starts a worker for each
core but one (`load({ workers: 3 })` says how many; `worker` says where
the file is) and shares the module's memory with them. `energy` stays an
ordinary function: the calling thread does pieces as well, and goes on
when all are done.

A page may share memory only when it is cross-origin isolated, that is,
when the server sends these with it:

```text
Cross-Origin-Opener-Policy: same-origin
Cross-Origin-Embedder-Policy: require-corp
```

Without them, or with `workers: 0`, the same module runs everything on one
thread, with a warning on the console for the first. Node needs nothing.

What a piece may do, on whichever thread it runs:

- allocate, take a `task.Mutex`, use `std.atomic`, call `par` again;
- panic: the panic goes on in who called `par`, as in one thread;
- not wait and not start a task (a panic): a piece runs to its end;
- not call JavaScript's functions (a panic): a worker has no page. Take
  what is needed before, and give back a result.

A trap in a piece (the stack is full) is the module's end: calls of `par`
panic from then on, and the page loads the module again.

Tasks (`task.spawn`) stay on the page's one thread. Atomic operations and a
lock on the heap cost a little everywhere, so the plain `web` profile has
neither.

## Panics {#wasm.panic}

A panic unwinds in WebAssembly as on the desktop: the `defer`s and drops
of every frame run, and `task.catch` stops it. In a `web` module
(`panic = js`) a panic that leaves an export is thrown to JavaScript as
`Error("panic: <message> at <file:line:col>")`, and the module can be
called again. An error JavaScript throws inside an import, or inside a
function it lent, unwinds the module's frames the same way and leaves
the export as itself. In a `wasi` program a panic nothing catches ends
it with its report and the exit code 101 (1 in a
[component](#wasm.wasip2)), after the `defer`s. This uses
WebAssembly exception handling in its standard form (current browsers,
Node and wasmtime).

The panic itself is the desktop's. As an export, `checked_div(1, 0)`
throws `Error("panic: division by zero at lib.mete:96:2")` in
JavaScript:

```mete
fn checked_div(a: i64, b: i64) -> i64 {
	a / b
}

fn main() {
	print(checked_div(7, 2))            // 3
	// print(checked_div(1, 0))         // PANIC: division by zero
}
```

A task whose stack is full panics with `stack overflow in task`; `join` and
`task.catch` get it like any panic. The first stack, `main`'s or an export's,
has 8 MB in memory, below everything else: a program that needs more, or more
than the engine's own stack, is stopped by the engine (a trap).

## Open {#wasm.open}

- `wasi` and `wasip2` have no threads: `std.par` runs in one piece there.
- undecided: interfaces of one's own in a component (WIT files): it imports
  WASI's and exports `wasi:cli/run`.
