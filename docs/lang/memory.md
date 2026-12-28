# Memory {#memory}

Level: intermediate. Read first: [structs](#structs), [arrays](#arrays).

Memory comes in three layers:

| Layer | What | For |
|---|---|---|
| ownership | automatic: no garbage collector, no `free` | everyone, the default |
| allocators | `context.allocator`, arenas, temp allocator | tuning |
| raw pointers | `*T`, `&x`, `p.*` | drivers, kernels, C interop |

Destructors (`fn drop(mut self)`) let a value clean up after itself.

## Ownership {#memory.ownership}

A heap value (`[..]T`, `map[K]V`, a struct or enum holding them) has
exactly one owner. When the owner's block ends, the memory is freed.
There is no `free`, no `delete` and no garbage collector.

Returning a heap value gives its ownership to the caller: it is moved
out, not freed.

A `{` at the start of a statement opens a block with its own scope. In
expression position `{` is a map literal.

```mete
fn load(n: i64) -> [..]f64 {
	let mut xs: [..]f64
	for i in 0..n {
		xs.append(i as f64)
	}
	xs                          // moved out to the caller, not freed
}

fn main() {
	{
		let tmp := load(4)      // allocated
		print(tmp)              // [0.0, 1.0, 2.0, 3.0]
	}                           // `tmp` is freed here
}
```

### Copy and move {#memory.move}

The type decides whether a value copies or moves:

- Types with heap data move: `[..]T`, maps, and structs or enums holding
  them.
- Everything else copies: numbers, `bool`, `char`, fixed arrays `[N]T` of
  them, and enums and structs made only of them.
- `str` copies: it is immutable and shares a reference-counted buffer
  safely. A struct holding only `str` and plain values copies; any other
  heap field makes it move.
- Types made for sharing (`atomic.Atomic`, `atomic.Ring`) neither copy
  nor move: they are used where they are
  ([atomics](lowlevel.md#lowlevel.atomic), [E0088](#E0088)).

`.clone()` is the explicit deep copy, a visible allocation. A move copies
nothing and counts nothing at run time.

```mete
fn main() {
	let a := [..][1.0, 2.0]
	let b := a                  // `a` moved to `b`
	// print(a)                 // ERROR: `a` was moved to `b`, use `a.clone()` to keep both
	let c := b.clone()          // an explicit copy
	print(b)                    // [1.0, 2.0]
	print(c)                    // [1.0, 2.0]

	let p := [1, 2, 3]
	let q := p                  // a fixed array of numbers: copied
	print(p)                    // [1, 2, 3]
	print(q)                    // [1, 2, 3]
}
```

### Where ownership moves {#memory.move-points}

Ownership moves only through:

- `let b := a` and `b = a`;
- `return`;
- storing into a struct field, a collection or a kept closure;
- passing to an `own` parameter.

A move inside an `if` counts for the code after it.

```mete
struct Dataset {
	name: str
	values: [..]f64
}

fn main() {
	let values := [..][1.0, 2.0, 3.0]
	let ds := Dataset{name: "ramp", values: values}
	// values.append(1.0)       // ERROR: `values` was moved into `ds`
	print(len(ds.values))       // 3

	let x := [..][1, 2]
	if len(x) > 1 {
		let y := x              // moved here...
	}
	// print(x)                 // ERROR: `x` may have been moved
	print("done")               // done
}
```

### Parameters {#memory.params}

A parameter has one of three modes. The signature always shows whether a
call takes the value.

| Written | Mode | Meaning |
|---|---|---|
| `x: T` | look | read-only, no copy (the default) |
| `x: mut T` | change | edits the caller's value in place (`mut self`, `[]mut T`) |
| `x: own T` | take | the value moves into the function (`own self` too) |

The default never takes ownership, so most calls are cheap and leave the
caller's values usable. Std examples of `own`: `append(mut self, x: own T)`,
`Channel.send(self, v: own T)`, `task.spawn(f: own fn() -> T)`,
`mem.Box.new(v: own T)`.

```mete
struct Dataset {
	name: str
	values: [..]f64
}

fn mean(xs: []f64) -> f64 {
	let mut total := 0.0
	for x in xs {
		total += x
	}
	total / len(xs) as f64
}

fn describe(d: Dataset) -> str {
	// let v := d.values        // ERROR: cannot move `values` out of a parameter; use d.values.clone()
	"{d.name}: {len(d.values)} values, mean {mean(d.values):.2}"
}

fn add_value(d: mut Dataset, x: f64) {
	d.values.append(x)          // changes the caller's Dataset
}

fn archive(store: mut [..]Dataset, d: own Dataset) {
	store.append(d)             // `append` itself takes `x: own T`
}

fn main() {
	let mut all: [..]Dataset
	let ds := Dataset{name: "ramp", values: [..][0.0, 1.0, 2.0]}
	let mut ds2 := Dataset{name: "extra", values: [..][0.0, 1.0]}
	add_value(ds2, 9.0)         // `mut`: ds2 changed, still ours
	print(describe(ds))         // ramp: 3 values, mean 1.00
	print(describe(ds2))        // extra: 3 values, mean 3.33
	archive(all, ds)            // `own`: `ds` moved into `all`
	archive(all, ds2)
	// print(describe(ds))      // ERROR: `ds` was moved into `archive`
	print(len(all))             // 2
}
```

### Moving a field {#memory.field-move}

A field moves only out of a variable the function owns (a local or an
`own` parameter), and then the whole variable moves: its other fields are
freed, and it can no longer be used. `w.out` as a result or a stored
value is fine when `w` is not used afterwards. Out of a plain parameter,
an item (`xs[0].f`) or a box, a field must be cloned.

A part of a new value (`pair().1`, `load().rows`) moves the same way: the
part goes where it is stored, and the rest is dropped. An item of a new
collection (`list()[0]`) that has a [destructor](#memory.drop) stays with
the collection: `pop()` or `remove(i)` gives it up.

`mem.take(x)` moves the value out of a part that cannot move by itself (a
field, an item, a `mut` parameter) and leaves the zero value of its type
there: `Chunk{code: mem.take(c.code)}`, nothing copied. A type without a
zero value (`mem.Box`) cannot be taken.

```mete
const mem := @import("std").mem

struct Dataset {
	name: str
	values: [..]f64
}

fn main() {
	let tmp_ds := Dataset{name: "tmp", values: [..][1.0, 2.0]}
	let vals := tmp_ds.values   // `tmp_ds` moved, its `name` freed
	// print(tmp_ds.name)       // ERROR: `tmp_ds` was moved to `vals`
	print(vals)                 // [1.0, 2.0]

	let mut d := Dataset{name: "d", values: [..][3.0]}
	let taken := mem.take(d.values)
	print(taken)                // [3.0]
	print(len(d.values))        // 0
}
```

### Temporaries {#memory.temporaries}

A temporary (a value no name holds: `make(x)` in
`print("{make(x).check()}")`) dies at the end of the statement that made
it, not of the block. A `let` keeps the temporaries of its value to the
end of the block, and so does an assignment of a view: the name may
point into them (`let v := make(5)[1..3]`).

## Views {#memory.views}

Slices (`[]T`, `[]mut T`) are views. They live in locals, parameters and
return values only. They cannot be stored in struct fields or
collections, so a view never outlives what it looks at.

A function can return a view of its parameter. The compiler infers which
argument the view comes from; the caller must keep that argument alive
and unchanged while the view is used. There are no lifetime annotations
anywhere in the language.

```mete
fn first_half(xs: []f64) -> []f64 {
	xs[..len(xs) / 2]
}

// struct Window { part: []f64 }    // ERROR: a struct field cannot be a view; store indexes or an owned [..]f64

fn main() {
	let mut data := [..][1.0, 2.0, 3.0, 4.0]
	let half := first_half(data)    // a view into `data`
	// data.append(1.0)             // ERROR: `data` is viewed by `half`
	print(half)                     // [1.0, 2.0]
	data.append(5.0)                // fine: `half` is not used any more
	print(len(data))                // 5
}
```

The source is what holds the memory, however the view reaches it. A view of
a map's value (`m[k][..]`, or `x[..]` in `for _, x in m`) looks into the map:
no entry may be changed or removed while it is used. A view of what a lock
guards looks into the guard. A task of a `task.scope` that changes a variable
changes it for the views around the scope too. A closure cannot return a view
of what it uses from outside.

```mete
fn main() {
	let mut m: map[str][..]i64
	m["a"] = [1, 2, 3]
	let v := m["a"][1..]
	// m.remove("a")                // ERROR: `m` is viewed by `v`
	print(v)                        // [2, 3]
	m.remove("a")
	print(len(m))                   // 0
}
```

## Closures {#memory.closures}

A closure used only inside its function (a local or an argument) reads
local variables directly: no copy, no move. A closure that is stored in
a struct or collection, or returned, takes the values it uses: they move
into it (types without heap data are copied). Either kind only reads them: a
closure cannot change a captured variable, nor move it on. What it makes it
gives back as its result; [a task](#concurrency.spawn) has more ways.

A closure that reads variables directly may not live on after one of them,
nor read the variable it is stored in. To wrap a function in another, make
the closure in a function that takes the first with `own` and returns it:
the closure then owns what it uses.

```mete
fn times_ten(next: own fn(i64) -> i64) -> fn(i64) -> i64 {
	fn(x: i64) -> i64 { next(x) * 10 }
}

fn main() {
	let mut run: fn(i64) -> i64 = fn(x: i64) -> i64 { x + 1 }
	for _ in 0..2 {
		// run = fn(x: i64) -> i64 { run(x) * 10 }  // ERROR: a closure stored in `run` cannot read `run`
		run = times_ten(run.clone())
	}
	print(run(1))                                   // 200
}
```

```mete
fn main() {
	let k := 3.0
	let shift := fn(v: f64) -> f64 { v - k }
	print(shift(10.0))                              // 7.0

	let names := [..]["a", "b"]
	let mut jobs: [..]fn() -> i64
	jobs.append(fn() -> i64 { len(names) })         // `names` moved into the closure
	// names.append("c")                            // ERROR: `names` was moved into a closure
	print(jobs[0]())                                // 2
}
```

## Graphs and trees {#memory.indexes}

Graphs and trees use indexes into an array, not pointers. A recursive
type (`enum Expr { Add(l: Expr, r: Expr) }`) needs a box, `mem.Box[T]`
(see [generics](generics.md#generics.types)).

```mete
struct Node {
	value: i64
	left: ?i64          // index into the tree array
	right: ?i64
}

fn main() {
	let mut tree: [..]Node
	tree.append(Node{value: 1, left: none, right: none})    // index 0
	tree.append(Node{value: 2, left: none, right: none})    // index 1
	tree.append(Node{value: 3, left: 0, right: 1})          // index 2, the root
	let root := tree[2]
	print(tree[root.left else 0].value)                     // 1
}
```

## Allocators {#memory.allocators}

Every allocation uses `context.allocator`, by default a fast
general-purpose allocator. `context` is passed implicitly to every
function; each task has its own. Assigning `context.allocator` lasts
until the end of the current block and is seen by every function called
from it, never by another task. Code that allocates does not change.

A task started with `task.spawn` or `task.thread` begins with the
program's default allocator; a task started inside `task.scope` (and
every `std.par` worker) begins with its parent's.

```mete
const mem := @import("std").mem

fn step(n: i64) -> i64 {
	let mut xs: [..]i64         // which allocator? whatever `context` says
	for i in 0..n {
		xs.append(i)
	}
	len(xs)
}

fn main() {
	// An arena: allocation is a pointer bump, freeing is one call for everything.
	let mut arena := mem.Arena.new(1024 * 1024)
	defer arena.free()
	{
		context.allocator = arena   // to the end of this block
		let mut total := 0
		for i in 0..1000 {
			total += step(10)       // no malloc / free for each
		}
		print(total)                // 10000
	}                               // the default allocator again

	// The temporary allocator: cleared with one call, e.g. once per frame.
	for frame in 0..3 {
		context.allocator = context.temp_allocator
		print(step(5))              // 5
		mem.free_temp()             // everything from this frame, at once
	}

	// Count the allocations of a block:
	let mut tracker := mem.Tracker.new(context.allocator)
	{
		context.allocator = tracker
		let n := step(1000)
	}
	print("tracked")                // tracked
}
```

`tracker ?` (the debug probe) prints the counts, for example
`Tracker{allocs: 21, frees: 21, peak: 8.0 MB, live: 0 B}`.

### Values that outlive their arena {#memory.arena-lifetime}

A value still alive when its arena is freed (`arena.free()`,
`mem.free_temp()`, the end of the task whose temp allocator made it)
stays valid: an arena's memory goes back when the last value allocated
from it dies. So moving a value out of the block of its allocator is
safe, and keeps that arena's memory for as long as the value lives;
`--dev` says so once, with the number of bytes kept.

Allocating from an arena after its `free()` is a panic; a second `free()`
does nothing. Raw blocks (`Allocator.alloc`) are not such values: they
end with their arena, as manual memory does.

## Raw pointers {#memory.pointers}

`*T` is an address: no ownership, no checks, the programmer is
responsible. It is meant for drivers, kernels, C interop and building
allocators. Lints and build profiles can forbid raw pointers, e.g. in
application code.

| Written | Meaning |
|---|---|
| `*T` | pointer type |
| `&x` | address of `x` |
| `p.*` | the value at `p`, to read or write |
| `@ptr(addr)` | a pointer from an integer |
| `mem.view(p, n)`, `mem.view_mut(p, n)` | the `n` values at `p` as a slice (`[]T`, `[]mut T`) |

```mete
const mem := @import("std").mem

fn main() {
	let mut counter: i64 = 0
	let p: *i64 = &counter
	p.* += 1
	print(counter)                      // 1

	// Manual allocation, manual free:
	let buf: []mut u8 = mem.alloc(u8, 4096)
	defer mem.free(buf)
	buf[0] = 0xFF
	print(buf[0])                       // 255
}
```

Memory a raw pointer gives (a device's buffer, a table a boot loader
left) is read as a slice with `mem.view`: from there every access is
checked against the count. The count is the programmer's promise, as
the pointer is; a negative one panics.

```mete
const mem := @import("std").mem

fn main() {
	let words: [4]u32 = [10, 20, 30, 40]
	let v := mem.view(&words[1] as *u32, 2)
	print(len(v))                       // 2
	print(v[1])                         // 30
	let mut bytes: [3]u8 = [1, 2, 3]
	let w := mem.view_mut(&bytes[0] as *u8, 3)
	w[2] = 9
	print(bytes[2])                     // 9
	let i := len(v)
	// print(v[i])                      // PANIC: index 2 out of bounds
	let n := i - 3
	// let bad := mem.view(&words[0] as *u32, n)   // PANIC: mem.view of a negative count
}
```

A memory-mapped hardware register at a fixed address (this writes to
the address, so it only runs on a machine that has it):

```mete {.fragment}
fn main() {
	const UART_DATA: usize = 0x4000_1000
	let reg: *u32 = @ptr(UART_DATA)
	reg.* = 0x41                        // write 'A' to the UART
}
```

`--dev` reports at exit: the allocation count, the peak memory, and any
memory still reachable only through raw pointers (leaks). With threads the
peak is near, not exact: each counts by itself, and tells the others every
32 KB. The count and the leaks are exact.

Giving the same block back twice (`mem.free(buf)` again) is a panic in
`--dev`: `a block of the heap was freed twice`. `--release` does not
look.

## Destructors {#memory.drop}

A type that writes `fn drop(mut self)` (the prelude's `Drop` interface;
nothing else may be called `drop`) runs it exactly once per value, when
its owner ends:

- at the end of its block, later declarations first;
- on `return`, `break`, `continue`, `try`, and while a panic unwinds;
- before the variable gets a new value;
- inside every container: array items, map values, `mem.Box`,
  `task.Shared` at its last reference, optionals, unions, enum variants,
  fields.

A value that moved away is not dropped: the compiler follows it, with a
hidden flag where only the run can tell. The value's own `drop` runs
first, then its fields', in declaration order. Globals are never dropped.

Such a type moves, whatever its fields are: two copies would release one
resource twice. `mem.drop(x)` ends a value early.

These are errors: a direct `x.drop()`, the built-in `.clone()` of such a
value (a `task.Shared` of it clones: one more reference), a variable of
such a type without a value, and moving a part out of it.

A release that can fail is a consuming method (`close(own self) -> !`);
`drop` stays silent. The `drop` of such a std type does the same work,
ignores the error, and in `--dev` says so once, with where the value was
made (`@caller()`).

A panic inside a `drop` is a panic: the value's fields and every other
value are still dropped, then it goes on. A panic inside a `drop` that
runs because of a panic ends the program.

```mete
const mem := @import("std").mem

struct Log {
	name: str
	made_at: str

	// `@caller()` as a default: the place of the call (--dev), "" (--release).
	fn open(name: str, made_at: str = @caller()) -> Log {
		print("open {name}")
		Log{name: name, made_at: made_at}
	}

	fn drop(mut self) {
		print("close {self.name}")
	}

	fn close(own self) -> ! {
		print("flush {self.name}")
	}
}

struct Bomb {
	fn drop(mut self) {
		panic("boom")
	}
}

fn main() {
	{
		let a := Log.open("a")          // open a
		let b := Log.open("b")          // open b
	}                                   // close b, then close a

	let c := Log.open("c")              // open c
	let d := c                          // one value, one drop
	mem.drop(d)                         // close c

	let e := Log.open("e")              // open e
	e.close() else {}                   // flush e, then close e

	// e.drop()                         // ERROR: a destructor cannot be called directly
	// print(c.name)                    // ERROR: `c` was moved
	// let f := Log.open("f").clone()   // ERROR: `Log` cannot be cloned: it has a destructor
	// let mut g: Log                   // ERROR: `Log` has no zero value: give `g` one at once
	// mem.drop(Bomb{})                 // PANIC: a destructor's own panic is a panic
	print("end")                        // end
}
```

The program prints `open a`, `open b`, `close b`, `close a`, `open c`,
`close c`, `open e`, `flush e`, `close e`, `end`.

### A value that goes back when it is no longer used {#memory.lent}

`drop` has `mut self`, so a field cannot be moved out of it. A guard that
gives a resource back (a pool's connection, a buffer) keeps it in a dynamic
array of one item: `pop` moves it out.

```mete
const task := @import("std").task

struct Conn {
	id: i64

	fn drop(mut self) {
		print("closed {self.id}")
	}
}

struct Lent {
	free: task.Mutex[[..]Conn]
	conn: [..]Conn

	fn id(self) -> i64 {
		self.conn[0].id
	}

	fn drop(mut self) {
		let mut free := self.free.lock()
		free.append(self.conn.pop())
	}
}

fn lend(free: task.Mutex[[..]Conn]) -> Lent {
	let mut list := free.lock()
	Lent{free: free, conn: [list.pop()]}
}

fn main() {
	let free := task.Mutex[[..]Conn].new([Conn{id: 7}])
	{
		let c := lend(free)
		print(c.id())           // 7
	}
	let left := free.lock()
	print(len(left))            // 1
}                               // closed 7
```

The value goes back on every way out: the end of the block, `return`, `try`,
a panic.

## Edge cases {#memory.edges}

```mete
const mem := @import("std").mem

struct Team {
	name: str
	people: [..]str
}

fn grow(xs: mut [..]i64) { xs.append(9) }

fn longest(a: []i64, b: []i64) -> []i64 {       // a view of what the caller has
	if len(a) > len(b) { a } else { b }
}

fn make() -> [..]i64 {
	let mut xs := [..][1]
	grow(xs)
	xs                                          // moves out: nothing is copied
}

fn main() {
	let mut t := Team{name: "a", people: ["ali", "vali"]}
	let people := mem.take(t.people)            // takes the field, leaves an empty one
	print("{len(people)} {len(t.people)}")      // 2 0
	t.people = people                           // moved back in
	let last := t.people.pop()                  // out of a list
	print("{last} {t.people}")                  // vali ["ali"]

	let xs := make()
	print(longest(xs, [5]))                     // [1, 9]
	let ys := if len(xs) > 5 { xs } else { [..][0] }        // may move `xs`
	print(ys)                                   // [0]
	// print(xs)                                // ERROR: `xs` may have been moved

	let mut s: [..]i64 = []
	for i in 0..3 {
		let part := [..][i]                     // a new one each turn, freed at its end
		s.append_all(part)
	}
	print(s)                                    // [0, 1, 2]
	let a := "text"
	let b := a                                  // a `str` is shared: both stay
	print("{a} {b}")                            // text text
}
```

## Not here {#memory.not}

| Looked for | In Mete |
|---|---|
| a garbage collector, `delete`, `free` | the owner's end frees; `mem.drop(x)` for earlier |
| lifetimes (`&'a T`) | nothing to write: a view cannot be kept in a struct |
| `&mut x` at the call | `f(x)`; the parameter says `mut` |
| `Rc`, `Arc`, two owners | `task.Shared[T]`; for a graph, a list of nodes and indexes into it |
| a struct that points into itself | an index |
| `move \|x\|` | a closure that is kept moves what it uses by itself |
| weak references | an index, or a key into a `map` |
