# Low-level control {#lowlevel}

Level: advanced. Read first: [raw pointers](#memory.pointers), [generics](#generics).

Mete gives low-level control for performance and hardware work: bounds
checks, SIMD, atomics, inline assembly, bit tricks, layout, raw
pointers. Every such feature is either a `@builtin` or a std module, so
low-level code is easy to find and review: search for `@` and `*`.

| Builtin | Does |
|---|---|
| `@checks(false)` | turns off index and overflow checks to the end of the block |
| `@fuse(false)` | forbids fused multiply-add to the end of the block |
| `@asm[T](code, ...)` | inline assembly |
| `@naked` | a function that is its assembly and nothing else |
| `@bitCast[T](v)` | the same bits as another type of the same size |
| `@sizeOf(T)`, `@alignOf(T)`, `@offsetOf(T, "field")` | layout facts |
| `@intFromPtr(p)`, `@ptr(addr)` | a pointer as an address, and back |

Everything else is std: `std.simd`, `std.atomic`, `std.bits`,
`mem.Aligned`, `math.wrapping_*` / `saturating_*` / `checked_*`.

There is no `unsafe` keyword. Low-level code is marked by `@` builtins
and `*T` pointers; `mete lint --deny lowlevel` rejects them in a package
that should not use any (application code, for example).

## Bounds checks {#lowlevel.checks}

Index checks are on in every mode. Usually they cost nothing: the
compiler removes a check when it can prove the index is in range, for
example after an `assert` on the lengths, or for `i` in `0..len(a)`.

When the compiler cannot prove it and you can, `@checks(false)` turns
off index and integer overflow checks until the end of the current
block. It is scoped like `context.allocator = ...`. It turns off the
checks only; it does not change what the code means. `mete prove` still
asks the indexes there ([contracts](#contracts.prove)).

```mete
fn dot(a: []f32, b: []f32) -> f32 {
	assert(len(a) == len(b))            // after this, b[i] is known to be in range
	let mut s: f32 = 0.0
	for i in 0..len(a) {                // i < len(a): no check left in the loop
		s += a[i] * b[i]
	}
	s
}

fn gather(src: []f32, idx: []u32, out: []mut f32) {
	assert(len(idx) == len(out))
	for i in 0..len(idx) {
		@checks(false)                  // from here to the end of this loop body
		out[i] = src[idx[i] as i64]     // the caller guarantees idx[i] < len(src)
	}
}

fn main() {
	print(dot([1.0, 2.0], [3.0, 4.0]))  // 11.0
	let mut out: [3]f32
	gather([10.0, 20.0, 30.0], [2, 0, 1], out)
	print(out)                          // [30.0, 10.0, 20.0]
}
```

## Exact float rounding {#lowlevel.fuse}

In `--release`, a float `a * b + c` may become one fused multiply-add.
Code that depends on every step being rounded, as compensated summation
does, keeps its block exact with `@fuse(false)`.

`@fuse(false)` is scoped like `@checks(false)`: to the end of the current
block, float `+`, `-` and `*` are never fused into a multiply-add, also
in `--release`. `@fuse(true)` gives the compiler the choice back. It
changes rounding only, never which operations run. `--dev` never fuses.

```mete
fn kahan_sum(xs: []f64) -> f64 {
	@fuse(false)                        // to the end of this function body
	let mut s := 0.0
	let mut c := 0.0
	for x in xs {
		let y := x - c
		let t := s + y
		c = (t - s) - y
		s = t
	}
	s
}

fn main() {
	print(kahan_sum([0.1, 0.2, 0.3]))   // 0.6
}
```

## SIMD {#lowlevel.simd}

Plain loops like `dot` above are vectorized automatically. For full
control, `simd.Vec[T, N]` is `N` values in one vector register; its
operators work on all lanes at once. `simd.lanes[T]()` is the best width
for the target (8 for `f32` with AVX2, for example).

A `simd.Vec[T, N]` stays in one vector register, also as a loop's
accumulator: `dot_simd` below is one vector multiply-add per step. Its
size and alignment are the vector's: `simd.Vec[f32, 4]` is 16 bytes,
aligned to 16. An odd lane count rounds the size up to a power of two
(`simd.Vec[f64, 3]` is 32 bytes).

```mete
const simd := @import("std").simd

fn dot_simd(a: []f32, b: []f32) -> f32 {
	assert(len(a) == len(b))
	const W := simd.lanes[f32]()        // best width for the target
	let mut acc := simd.Vec[f32, W].splat(0.0)
	let n := len(a) - len(a) % W
	for i := 0; i < n; i += W {
		let va := simd.Vec[f32, W].load(a[i..])
		let vb := simd.Vec[f32, W].load(b[i..])
		acc = acc + va * vb             // W multiplies and adds per step
	}
	let mut s := acc.sum()              // add the lanes together
	for i in n..len(a) {                // the leftover tail
		s += a[i] * b[i]
	}
	s
}

fn main() {
	print(dot_simd([1.0, 2.0, 3.0, 4.0, 5.0], [1.0, 1.0, 1.0, 1.0, 1.0]))  // 15.0
	print(@sizeOf(simd.Vec[f32, 4]))    // 16
	print(@alignOf(simd.Vec[f32, 4]))   // 16
	print(@sizeOf(simd.Vec[f64, 3]))    // 32
}
```

### Measure first {#lowlevel.bench}

The plain loop is usually close to the hand-written vector one: try it
first, measure with `bench` blocks (`mete bench`), then go lower. On
x86-64 with AVX2, for 4096 floats, the two `dot` functions above
typically take 0.41 µs (plain loop) and 0.38 µs (`simd.Vec`).

```mete {.fragment}
bench "dot: plain loop (auto-vectorized)" { dot(A, B) }
bench "dot: simd.Vec" { dot_simd(A, B) }

test "simd matches plain" {
	assert(math_close(dot(A, B), dot_simd(A, B)))
}
```

## Atomics {#lowlevel.atomic}

`std.atomic` has CPU-level atomic operations. No threads are needed:
they are also used between an interrupt and the main code (see
[profiles](#profiles)).

`atomic.Atomic[T]` holds an integer, `bool`, `f32` or `f64`. A float
adds with a compare-exchange loop and compares by its bits.
`compare_exchange(old, new)` gives `true` when the value was `old` and
is now `new`.

Memory orders are `Relaxed`, `Acquire`, `Release`, `AcqRel` and
`SeqCst`, the same names as in C11, C++ and Rust. `SeqCst` is the
default; a weaker, cheaper one is a named argument `order:`.

Atomic types are made for sharing: they change inside a global (a
top-level `let`, see [profiles](#profiles.globals)), and that is how a C
callback reaches the program.

They are shared where they are, so they are never copied ([E0088](#E0088)):
one held by a global, an item, a field or a variable is used there, by
its methods, by a `mut` parameter (which takes a global's too) or by its
address; `let w := counter`, or a parameter `x: atomic.Atomic[u64]`, would
be a second atomic whose changes reach no one. A new one is stored
anywhere.

```mete
const atomic := @import("std").atomic
const task := @import("std").task

let counter := atomic.Atomic[u64].new(0)
let ready := atomic.Atomic[bool].new(false)
let data := atomic.Atomic[u64].new(0)
let slot := atomic.Atomic[u32].new(0)

fn count_events(n: i64) {
	task.scope(fn(sc: task.Scope) {
		for _ in 0..4 {
			sc.spawn(fn() {
				for _ in 0..n {
					counter.add(1)                          // default order: SeqCst
				}
			})
		}
	})
}

fn publish(v: u64) {
	data.store(v, order: atomic.Order.Relaxed)
	ready.store(true, order: atomic.Order.Release)          // data visible before ready
}

fn try_claim(me: u32) -> bool {
	slot.compare_exchange(0, me)        // true if it was 0 and is now `me`
}

fn main() {
	count_events(1000)
	print(counter.load())               // 4000
	publish(42)
	if ready.load(order: atomic.Order.Acquire) {
		print(data.load())              // 42
	}
	print(try_claim(5))                 // true
	print(try_claim(6))                 // false
	let f := atomic.Atomic[f64].new(1.5)
	f.add(1.0)
	print(f.load())                     // 2.5
}
```

### Ring buffer {#lowlevel.ring}

`atomic.Ring[T, N]` passes up to `N` values from one thread to one other
without a lock or the heap: `push` gives a `bool`, `pop` gives a `?T`.

```mete
const atomic := @import("std").atomic

fn main() {
	let r := atomic.Ring[i64, 4].new()
	print(r.push(1))                    // true
	print(r.pop())                      // 1
	print(r.pop())                      // none
}
```

## Inline assembly {#lowlevel.asm}

`@asm[T](code, ...)`: `T` is the result type; `@asm(code)` has no
result. The code is a string in the target's assembler syntax (Intel
syntax for x86-64). Registers are named arguments: `inputs` (a map from
register to value), `output` (the register holding the result) and
`clobbers` (registers the code changes). The compiler fills the inputs
and reads the output.

Assembly is target-specific, so these blocks are only parsed here: the
first two are x86-64, the last ARM Cortex-M.

```mete {.fragment}
fn cpu_cycles() -> u64 {
	// x86-64: read the time-stamp counter into rdx:rax.
	@asm[u64](
		"""
		rdtsc
		shl rdx, 32
		or  rax, rdx
		""",
		output: "rax",
		clobbers: ["rdx"],
	)
}

fn add_with_asm(a: u64, b: u64) -> u64 {
	@asm[u64]("add rax, rbx", inputs: {"rax": a, "rbx": b}, output: "rax")
}

fn disable_interrupts() {
	@asm("cpsid i")                     // ARM Cortex-M: no result, no registers
}
```

## Naked functions {#lowlevel.naked}

`@naked` on the first line of an `extern fn` makes the function its
assembly and nothing else: the compiler adds no code at its start or
end, no stack frame, no return. It is for the few places where even
that code is wrong: what a signal handler returns through, a context
switch, a program's first instruction.

- The body holds `@asm(code)` statements only, with no `inputs:` and no
  result: there is no code that could fill a register or read one.
- The function is an `extern fn` of numbers and pointers. The assembly
  finds its arguments where the C calling convention puts them, leaves
  its result where C expects it, and returns by itself (`ret`).
- Called from Mete, taken as an `extern fn(...)` value or called from C,
  it is the same code: the function's address is its first instruction.

Assembly is target-specific, so this block is only parsed here; it is
AArch64.

```mete {.fragment}
extern fn add_seven(x: i64) -> i64 {
	@naked
	@asm("add x0, x0, #7")              // the argument and the result are x0
	@asm("ret")
}

fn fourty_two() -> i64 {
	add_seven(35)                       // 42
}

fn plain(x: i64) -> i64 {
	// @naked                           // ERROR: a `@naked` function is an `extern fn`
	x
}

extern fn with_value(x: i64) -> i64 {
	// @naked
	// let y := x + 7                   // ERROR: a `@naked` function holds `@asm(code)` and nothing else
	x
}
```

## Bits and raw representation {#lowlevel.bits}

`std.bits` counts and moves bits. `@bitCast[T](v)` reinterprets the bits
of a value as another type of the same size. `std.math` has wrapping,
saturating and checked arithmetic; checked gives an optional, `none` on
overflow.

```mete
const bits := @import("std").bits
const math := @import("std").math

fn main() {
	let x: u32 = 0b0010_1100
	print(bits.popcount(x))                                 // 3
	print(bits.leading_zeros(x))                            // 26
	print(bits.trailing_zeros(x))                           // 2
	print(bits.rotate_left(x, 4) == 0b0010_1100_0000)       // true
	print(bits.byte_swap(0x1122_3344 as u32) == 0x4433_2211)   // true

	let raw := @bitCast[u32](1.0 as f32)
	print(raw == 0x3F80_0000)           // true
	print(@bitCast[f32](raw))           // 1.0

	print(math.wrapping_add(250 as u8, 10))     // 4
	print(math.saturating_add(250 as u8, 10))   // 255
	print(math.checked_add(250 as u8, 10))      // none
}
```

## Layout and alignment {#lowlevel.layout}

An `extern struct` has C layout: fields in order, never reordered.
`mem.Aligned[T, N]` gives a value its own `N`-byte alignment, for
example a cache line per counter, so cores do not share a line (false
sharing).

```mete
const atomic := @import("std").atomic
const mem := @import("std").mem

extern struct Header {
	magic: u32
	version: u16
	flags: u16
	length: u64
}

struct PerCore {
	hits: mem.Aligned[atomic.Atomic[u64], 64]       // its own 64-byte line
	misses: mem.Aligned[atomic.Atomic[u64], 64]
}

fn main() {
	print(@sizeOf(Header))                  // 16
	print(@alignOf(Header))                 // 8
	print(@offsetOf(Header, "length"))      // 8
	print(@alignOf(PerCore))                // 64
}
```

## Pointer arithmetic {#lowlevel.pointers}

`p.offset(i)` is the address `p + i * size`, with no checks; `.*` reads
or writes through a pointer. `p.slice(n)` is the `n` items from `p` as a
`[]mut T`, without a copy: nobody checks that they are there, or that
they live as long as the slice. `@intFromPtr(p)` gives the address as a
`usize`, and `@ptr(addr)` makes a pointer from one.

```mete
fn sum_raw(p: *f64, n: i64) -> f64 {
	let mut s := 0.0
	for i in 0..n {
		s += p.offset(i).*              // address p + i * 8, no checks
	}
	s
}

fn main() {
	let xs := [1.0, 2.0, 3.0]
	print(sum_raw(&xs[0], 3))           // 6.0

	let mut ys := [1, 2, 3]
	let view := (&ys[0]).slice(2)       // []mut i64
	view[0] = 9
	print(view)                         // [9, 2]
	print(ys)                           // [9, 2, 3]

	let mut x: i64 = 7
	let p := &x
	let addr := @intFromPtr(p)          // usize
	let q: *i64 = @ptr(addr)            // and back
	q.* = 8
	print(x)                            // 8
}
```

## Edge cases {#lowlevel.edges}

- `@checks(false)` lasts to the end of its block and does not reach the
  functions called there.
- A checked index that is proven costs nothing: look first with
  `mete check --checks` ([the checks left](#build-test.checks)).
- `mem.alloc` gives memory as it is: read nothing before it is written.
- `@bitCast` needs two types of one size; `as` changes the value,
  `@bitCast` only its reading: `1.0 as i64` is 1.

## Not here {#lowlevel.not}

| Looked for | In Mete |
|---|---|
| `unsafe { }` | no such word; `mete lint --deny lowlevel` refuses all of it in a project |
| `volatile` | [`std.mmio`](#std-mmio) |
| `__builtin_popcount`, `clz` | [`std.bits`](#std-bits) |
| bit-fields | shifts and masks; C's own through `@cImport` |
| inline assembly for Intel's syntax | the syntax of the target's assembler |
