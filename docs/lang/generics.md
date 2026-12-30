# Generics and compile time {#generics}

Level: intermediate. Read first: [functions](#functions), [structs](#structs).

Generics, value parameters, compile-time evaluation and reflection are
one mechanism: code that runs at compile time. Three things mark it:

| Written | Meaning |
|---|---|
| `const X := ...` | a value computed at compile time |
| `[T]`, `[N: i64]` | parameters known at compile time |
| `@name(...)` | compiler builtins |

There is no `comptime` keyword and there are no macros: reflection plus
normal code does that job.

## Generic functions {#generics.functions}

`[T]` after a function or type name declares compile-time parameters. It
is the short form of a compile-time `T: type` parameter: one mechanism
underneath, not a separate generics system.

Each set of arguments produces its own compiled code (monomorphization):
`max[i64]` and `max[f64]` are separate functions, as fast as hand-written
ones.

```mete
fn max[T](a: T, b: T) -> T {
	if a > b { a } else { b }
}

fn swap_pair[A, B](a: A, b: B) -> (B, A) {
	(b, a)
}

fn main() {
	print(max(3, 5))                    // 5
	print(max(2.5, 1.0))                // 2.5
	print(max("abc", "abd"))            // abd
	print(max[f32](1, 2))               // 2.0
	print(swap_pair(1, "one"))          // ("one", 1)
	// max(1, 2.5)                      // ERROR: T is i64 from `1` but `2.5` is f64
}
```

### Inference {#generics.inference}

Type arguments are inferred at calls and literals. Write them only when
inference cannot decide: `max[f32](1, 2)`, `Stack[i64]`.

A parameter that no typed argument fixes takes its type from what the
call must give, through `?T` / `E!T` and `else`: with
`fn pick[T](c: bool, v: T) -> ?T`, `let a: i32 = pick(c, 5) else y` makes
`T` an `i32`. With nothing expected, a fallback with its own type does
(`... else n`).

What the call must give also reaches the generic calls in its arguments
(an argument, an item of an array or a tuple) when nothing else fixes
their parameter: with `column[M](xs: own [..]E[M]) -> E[M]`, in
`let r: E[Msg] = column([..][text("a")])` the `M` of `text` is `Msg`. The
receiver of a method call is given nothing: in `text[Msg]("a").on(m)` the
type is written.

A parameter can have a default, like a function parameter:
`fn zeros[T = f64, N: i64](shape: [N]i64)`, called as `nd.zeros([3, 4])`.

```mete
fn pick[T](c: bool, v: T) -> ?T {
	if c { v } else { none }
}

fn main() {
	let y: i32 = 9
	let a: i32 = pick(false, 5) else y
	print(a)                            // 9
}
```

`[` after a name is generic arguments when the name is a generic function
or type, and indexing otherwise; the compiler decides after name
resolution.

## Constraints {#generics.constraints}

Constraints are optional:

| Written | Checked |
|---|---|
| `[T]` | where it is used: an error names the operation and the line in the generic body |
| `[T: Ordered]` | at the signature: the error stops at the call |

Several constraints: `[T: Ordered + Hashable]`. Constraints are
interfaces; `Ordered`, `Number` and `Float` come from the prelude.

Methods of a generic type are checked for an instance when they are
used, so `OrderedMap[K, V]` may have an `eq` that needs `==` on `V` and
still hold values without one, as long as nothing compares maps.

```mete
struct Sample {
	id: i64
}

fn max[T](a: T, b: T) -> T {
	if a > b { a } else { b }
}

fn clamp[T: Ordered](x: T, lo: T, hi: T) -> T {
	if x < lo { lo } else if x > hi { hi } else { x }
}

fn mean[T: Float](xs: []T) -> T {
	let mut total: T = 0.0
	for x in xs {
		total += x
	}
	total / len(xs) as T
}

fn main() {
	let s := Sample{id: 1}
	print(clamp(15, 0, 10))             // 10
	print(mean([1.0, 2.0, 6.0]))        // 3.0
	// let k := clamp(s, s, s)          // ERROR: `Sample` is not `Ordered`
}
```

Without a constraint the error points into the generic body, at the
operation that fails, and names the instance: `max(s, s)` above is
reported at `a > b` in `max` as ``max[Sample]: `>` is not defined for
`Sample` ``. A checked line must fail at its own line, so this one is
shown unchecked:

```mete {.skip}
	let m := max(s, s)                  // error at `a > b`: max[Sample]: `>` is not defined for `Sample`
```

## Generic structs and enums {#generics.types}

Structs and enums take parameters the same way. Their type arguments are
inferred from a literal, or written: `Pair[str, f64]{...}`.

```mete
struct Stack[T] {
	items: [..]T

	fn push(mut self, x: T) {
		self.items.append(x)
	}

	fn pop(mut self) -> ?T {
		if len(self.items) == 0 {
			return none
		}
		self.items.pop()
	}
}

struct Pair[A, B] {
	first: A
	second: B
}

fn main() {
	let mut s: Stack[i64]
	s.push(1)
	s.push(2)
	print(s.pop() else 0)               // 2

	let pair := Pair[str, f64]{first: "pi", second: 3.14159}
	let pair2 := Pair{first: 1, second: true}   // Pair[i64, bool]
	print(pair.first)                   // pi
	print(pair2.second)                 // true
}
```

### Methods and the type arguments {#generics.methods}

A method of a generic type is checked for an instance when the program
uses it there. `Stack[Hook]` may be made although some method of `Stack`
compares or sorts its items and a `Hook` cannot be compared: the error
comes only if that method is called for `Stack[Hook]`, and names the call.

### `format` of an instance {#generics.format}

`format` is the one method nothing calls by name: a string's `{x}`,
`print` and a probe reach it by the type. So it goes by the type
arguments: an instance has its type's `format` when every type argument
has a text form. An instance of items that have none (a function, a
pointer, a struct that holds one) is a type like any other; it has no
text form, and writing it into a string is an error where it is written.

```mete
struct Pair[A, B] {
	a: A
	b: B

	pub fn format(self) -> str {
		"<{self.a} | {self.b}>"
	}
}

struct Hook {
	run: fn(i64) -> i64
}

fn double(x: i64) -> i64 {
	x * 2
}

fn main() {
	let plain := Pair[i64, str]{a: 1, b: "one"}
	print(plain)                        // <1 | one>

	let hooked := Pair[i64, Hook]{a: 7, b: Hook{run: double}}
	print(hooked.a)                     // 7
	// print(hooked)                    // ERROR: cannot print a `Pair[i64, Hook]`
}
```

A type argument with its own `format` has a text form whatever it holds,
so giving `Hook` a `format` gives `Pair[i64, Hook]` its own back.

### Boxes and recursive types {#generics.box also=mem.Box,std.mem.Box,Box.new,mem.Box.new}

A recursive enum needs a box: `mem.Box[T]` owns one `T` on the heap and
moves like `[..]T`. Fields and methods reach through the box
(`l.eval()`); the value itself is `b.*`, as through a pointer.

```mete
const mem := @import("std").mem

enum Expr {
	Num(v: f64)
	Add(l: mem.Box[Expr], r: mem.Box[Expr])
	Mul(l: mem.Box[Expr], r: mem.Box[Expr])

	fn eval(self) -> f64 {
		match self {
			Num(v) => v
			Add(l, r) => l.eval() + r.eval()
			Mul(l, r) => l.eval() * r.eval()
		}
	}
}

fn main() {
	// 2 * (3 + 4)
	let expr := Expr.Mul(
		mem.Box.new(Expr.Num(2.0)),
		mem.Box.new(Expr.Add(mem.Box.new(Expr.Num(3.0)), mem.Box.new(Expr.Num(4.0)))),
	)
	print(expr.eval())                  // 14.0
}
```

| | |
|---|---|
| `mem.Box.new(v)` | moves `v` to the heap |
| `b.*` | the value; reading it out copies a number and needs `.clone()` for what moves |
| `b.field = x`, `b.method()` | through the box, without `.*` |
| `?mem.Box[T]` | a link that may be empty; its zero value is `none`, and a plain box put there is wrapped |
| `b.clone()` | a copy of the box and all under it |

A list or a tree that changes is shortest with an enum: `mut n` in a `match`
is the node itself, in its place.

```mete
const mem := @import("std").mem

enum Tree {
	Empty
	Node(key: i64, left: mem.Box[Tree], right: mem.Box[Tree])
}

fn insert(t: mut Tree, new: i64) {
	match t {
		Empty => t = Tree.Node(new, mem.Box.new(Tree.Empty), mem.Box.new(Tree.Empty))
		Node(key, mut left, mut right) => {
			if new < key {
				insert(left.*, new)
			} else if new > key {
				insert(right.*, new)
			}
		}
	}
}

fn show(t: Tree) {
	if let Node(key, left, right) := t {
		show(left.*)
		print(key)
		show(right.*)
	}
}

fn main() {
	let mut t := Tree.Empty
	for key in [5, 2, 8] {
		insert(t, key)
	}
	show(t)
	// 2
	// 5
	// 8
}
```

With `?mem.Box[Node]` the node is taken out, changed and put back
([optionals](#errors.if-let.change)).

A value does not move out of a box (`b.*` and `b.field` are [E0062](../errors/E0062.md)
for what moves). `mem.take(b.field)` takes it and leaves the zero value; for a
`T` that may have none keep the field as `?T`, whose zero value is `none`:

```mete
const mem := @import("std").mem

struct Node[T] {
	value: ?T
	next: ?mem.Box[Node[T]] = none
}

struct Stack[T] {
	top: ?mem.Box[Node[T]] = none

	fn push(mut self, v: own T) {
		self.top = mem.Box.new(Node[T]{value: v, next: mem.take(self.top)})
	}

	fn pop(mut self) -> ?T {
		let mut node := mem.take(self.top) else { return none }
		self.top = mem.take(node.next)
		mem.take(node.value)
	}

	/// Every value, the newest first; `start` is carried from one to the next.
	fn fold[S](self, start: own S, f: fn(S, T) -> S) -> S {
		fold_from(self.top, start, f)
	}
}

fn fold_from[T, S](at: ?mem.Box[Node[T]], start: own S, f: fn(S, T) -> S) -> S {
	if let node := at {
		if let v := node.value {
			return fold_from(node.next, f(start, v), f)
		}
	}
	start
}

fn main() {
	let mut s: Stack[str]
	s.push("ab")
	s.push("cde")
	print(s.fold(0, fn(n: i64, v: str) -> i64 { n + len(v) }))    // 5
	print(s.pop())                      // cde
	print(s.pop())                      // ab
	print(s.pop())                      // none
}
```

Calls that walk such a chain, and freeing it, go as deep as it is long: tens
of thousands of links overflow the stack ([P0009](../errors/P0009.md)). Limit
the depth of what comes from outside, or keep the nodes in an array and link
them by [index](#memory.indexes).

`fold` is also how a visitor collects: a closure cannot change a variable
around it, so the result goes from call to call.

## Value parameters {#generics.values}

A parameter in `[...]` can be a compile-time value, not only a type
(`[N: i64]`). Because sizes can be parameters, the size of an array is
part of its type, and `dot` below rejects arrays of different lengths at
compile time.

```mete
fn dot[N: i64](a: [N]f64, b: [N]f64) -> f64 {
	let mut s := 0.0
	for i in 0..N {
		s += a[i] * b[i]
	}
	s
}

struct Vector[T: Number, N: i64] {
	data: [N]T

	fn norm(self) -> f64 {
		let mut s := 0.0
		for x in self.data {
			s += (x as f64) ** 2
		}
		s ** 0.5
	}
}

const Vec3 := Vector[f64, 3]

fn main() {
	print(dot([1.0, 2.0, 3.0], [4.0, 5.0, 6.0]))    // 32.0
	// dot([1.0, 2.0], [1.0, 2.0, 3.0])             // ERROR: N is 2 and 3
	let v := Vec3{data: [3.0, 4.0, 0.0]}
	print(v.norm())                                 // 5.0
}
```

## Type aliases {#generics.alias}

A type alias can be a plain constant: `const Vec3 := Vector[f64, 3]`,
`const Real := f64`.

Such a constant works inside a function too, up to the end of its block,
and may use the function's compile-time parameters. It may also name a
module or a function (`const math := std.math`) or a variable's type
(`const T := @typeOf(x)`). Inside its block it hides a type of the file
with the same name.

```mete
struct Pair[T] {
	a: T
	b: T
}

fn swap[T](p: Pair[T]) -> Pair[T] {
	const P := Pair[T]
	P{a: p.b, b: p.a}
}

fn main() {
	const Ints := Pair[i64]
	let q := swap(Ints{a: 1, b: 2})
	print(q.a)                  // 2
	// let v := Ints            // ERROR: `Ints` is a type, not a value
}
```

`type Name = T` (`pub type` to export it) names any type, also one a
constant cannot spell: a function type, a tuple, an array, `?T`,
`map[K]V`. It is not a new type: `Name` and `T` are the same type
everywhere, in signatures, fields, literals (`Alias{...}`), static calls
and `match`. The names in `T` are those declared above it in the file, or
imported.

`type` is a contextual word: it starts a declaration only as `type Name =`
at the top level, so `type` stays a usable name (a field `type: str`).

```mete
type Callback = fn(i64) -> i64
type Entry = (i64, str)

fn main() {
	let double: Callback = fn(x: i64) -> i64 { x * 2 }
	let entry: Entry = (double(21), "answer")
	print(entry)                        // (42, "answer")
}
```

## Compile-time evaluation {#generics.comptime}

A normal function runs at compile time when its result is a `const`. The
value is baked into the binary; nothing runs at startup. A function used
for a `const` may not do I/O.

```mete
const math := @import("std").math

fn build_sin_table(n: i64) -> [..]f64 {
	let mut t: [..]f64
	for i in 0..n {
		t.append(math.sin(2.0 * math.PI * i as f64 / n as f64))
	}
	t
}

const SIN_TABLE := build_sin_table(1024)

fn main() {
	print(SIN_TABLE[256])               // 1.0
}
```

### Conditions known at compile time {#generics.comptime-if}

An `if` or `for` whose condition or items are known at compile time is
resolved or unrolled by the compiler: each instance contains only the
code for its own arguments. When the taken branch returns (as in `sum`
below), the rest of the body is the other branch: for that instance it is
not type-checked, only its names are resolved.

An `if` used as a value whose condition is written `true` / `false`
still has both branches checked, so a literal branch takes the other's
type; only the taken one is kept.

```mete
fn sum[T: Number](xs: []T) -> T {
	if T == f32 {
		return 0.0                      // a special fast path would go here
	}
	let mut s: T = 0
	for x in xs {
		s += x
	}
	s
}

fn main() {
	print(sum([1, 2, 3]))               // 6
}
```

### What a const can compute {#generics.comptime-values}

- String interpolation gives the same text as at run time (`"{x:.2}"`,
  arrays, tuples, optionals).
- `mut` parameters and `mut self` methods work as at run time, so
  `to_json` below, with its `fmt.Builder`, can compute a `const`.
- Maps work while a `const` is computed, in insertion order, as at run
  time. A map may also be the value of a `const`, or a part of it: its
  table is in the binary and nothing runs at startup. Its keys are
  integers, `bool`, `char` or `str` (a tuple or struct key is not
  supported there yet). A copy that is kept (`let mut m := WORDS`) is a
  map of its own.
- One `const` may run 10 M steps, a guard against endless loops. A
  project raises it with `[comptime] steps = N` in `mete.toml`.
- Integer overflow is checked in every mode: a `const` that overflows is
  a compile error, also in `--release` (code under `@checks(false)`, such
  as `math.wrapping_add`, still wraps).

```mete
fn squares(n: i64) -> map[i64]i64 {
	let mut m: map[i64]i64
	for i in 0..n {
		m[i] = i * i
	}
	m
}

const SQUARES := squares(4)
const LABEL := "{3.14159:.2}"

fn main() {
	print(SQUARES[3])                   // 9
	print(LABEL)                        // 3.14
}
```

## Reflection {#generics.reflection}

Builtins of this page: `@typeInfo`, `@typeOf`, `@typeName`, `@sizeOf`,
`@field`, `@fieldDefault`, `@compileError`, and for enums `@isVariant`,
`@variantPayload`, `@variantInit`.

`@typeInfo(T)` describes a type at compile time. A loop over its fields
runs at compile time too, so each field can have a different type.
`@compileError(msg)` stops the compilation with `msg` when it is reached
in code that is kept. A condition known at compile time keeps only its branch
taken: `T == f64`, `info.is_struct`, and comparisons of `@sizeOf(T)` and
`@alignOf(T)` (the target's layout), so `if @sizeOf(T) > 32 {
@compileError("too big") }` stops only the instances it is about.

```mete
const fmt := @import("std").fmt

fn to_json[T](v: T) -> str {
	let info := @typeInfo(T)
	if not info.is_struct {
		@compileError("to_json: {@typeName(T)} is not a struct")
	}
	let mut out := fmt.Builder.new()
	out.write("\{")
	for i, f in info.fields {           // unrolled at compile time
		if i > 0 {
			out.write(", ")
		}
		out.write("\"{f.name}\": {@field(v, f.name)}")
	}
	out.write("\}")
	out.done()
}

struct Sample {
	id: i64
	temp: f64
	ok: bool
}

fn main() {
	print(to_json(Sample{id: 7, temp: 21.5, ok: true}))    // {"id": 7, "temp": 21.5, "ok": true}
	print(@sizeOf(Sample))              // 24
	let total := 6
	print(@typeName(@typeOf(total)))    // i64
	// let j := to_json(42)             // ERROR: to_json: i64 is not a struct
}
```

### `@typeInfo` {#generics.type-info}

`@typeInfo(T)` has:

| Field | Of | Value |
|---|---|---|
| `kind`, `name` | any type | |
| `is_struct`, `is_enum` | any type | |
| `fields` | a struct | each with `name`, `type`, `index` and `has_default` |
| `bits`, `signed` | a number | `u8`: 8, false |
| `len` | a fixed array | |
| `elem` | an array, slice, dynamic array, optional, pointer, `mem.Box` (`kind` "box"), `E!T` | the type inside; for `E!T` the type of its value, whose `kind` is "nothing" for `E!` |
| `key`, `value` | a map | |
| `variants` | an enum | see below |

`elem`, `key`, `value` and a field's `type` are types: they stand
wherever a type may: a generic argument (`decode[info.elem](x)`,
`parse[f.type](text)`), `@typeInfo(f.type)`, `if info.key == str`. So
generic code walks any type both ways: `json.stringify(v)` and
`json.decode[User](text)`.

### `@field` {#generics.field}

`@field(v, name)` reads a field by a compile-time name. It is also a
place: `@field(out, f.name) = x` sets the field as `out.x = ...` would,
with the same rules (`out` must be `let mut`, the value must have the
field's type). So generic code can fill a struct field by field
(`flag.parse`, a decoder).

```mete
struct Point {
	x: i64
	y: i64
}

fn fill[T](n: i64) -> T {
	let mut out: T
	for f in @typeInfo(T).fields {
		@field(out, f.name) = n
	}
	out
}

fn main() {
	let p := fill[Point](4)
	print(p.x + p.y)                    // 8
}
```

`f.has_default` says whether the struct gives the field a default, and
`@fieldDefault(T, f.name)` is that value, as a literal that leaves the field
out has it. Without a default it is a compile error: ask first.

```mete
struct Server {
	host: str
	port: i64 = 8080
}

fn defaults[T]() -> T {
	let mut out: T
	for f in @typeInfo(T).fields {
		if f.has_default {
			@field(out, f.name) = @fieldDefault(T, f.name)
		}
	}
	out
}

fn main() {
	print(defaults[Server]())           // Server{host: "", port: 8080}
}
```

### Enums {#generics.variants}

An enum is walked by its variants: `for var in info.variants` runs its
body once per variant, at compile time, as `for f in info.fields` does
for a struct. A variant has:

| Field | Value |
|---|---|
| `name` | its name |
| `value` | what `v as i64` gives for it (the variant's number when it carries data) |
| `index` | its position |
| `arity` | how many fields |
| `payload` | a type: the field's own type for one field, a tuple for more, nothing when `arity` is 0 |

Three builtins take a value apart and build one:

| Builtin | Gives |
|---|---|
| `@isVariant(v, var.name)` | `bool`: `v` is that variant |
| `@variantPayload(v, var.name)` | its fields, of type `var.payload` |
| `@variantInit(T, var.name)` | a variant without fields |
| `@variantInit(T, var.name, payload)` | one with fields |

`@variantPayload` of a value that is another variant is a panic, and of a
variant without fields a compile error: test with `@isVariant` first.
With them generic code converts any enum both ways (`std.web.wire`).

```mete
enum Shape {
	Dot
	Circle(r: f64)
}

fn describe[T](v: T) -> str {
	for var in @typeInfo(T).variants {
		if @isVariant(v, var.name) {
			return "{var.name}, {var.arity} field(s)"
		}
	}
	"?"
}

fn main() {
	print(describe(Shape.Circle(2.0)))  // Circle, 1 field(s)
	print(describe(Shape.Dot))          // Dot, 0 field(s)
}
```

## Edge cases {#generics.edges}

```mete
struct Pair[A, B] {
	a: A
	b: B

	fn swap(self) -> Pair[B, A] { Pair[B, A]{a: self.b, b: self.a} }
}

fn zero[T: Number]() -> T { 0 as T }

fn repeat[T, N: i64](v: T) -> [N]T { [v; N] }

fn describe[T](x: T) -> str {
	if T == str { "text {x}" } else { "other {x}" }         // chosen while compiling
}

fn main() {
	let p := Pair{a: 1, b: "x"}                 // the types come from the values
	print(p.swap().a)                           // x
	print(zero[f64]())                          // 0.0
	// print(zero())                            // ERROR: cannot infer `T` for `zero`
	print(repeat[bool, 3](true))                // [true, true, true]
	print(describe("a"))                        // text a
	print(describe(2))                          // other 2
}
```

## Not here {#generics.not}

| Looked for | In Mete |
|---|---|
| `fn f<T>(x: T)` | `fn f[T](x: T)` |
| `where T: A, U: B` | the bounds stand in the brackets: `[T: A, U: B]`, two on one: `[T: A + B]` |
| `impl Trait`, `dyn Trait` | `[T: Shape]` for one type a call; `s: Shape` for any |
| macros, `#[derive]` | a function over `@typeInfo(T).fields`; `==`, `hash` and text come by themselves |
| another body for one type (specialization) | `if T == str { … }` inside |
| types of types (`T<U>` with an unknown `T`) | write the types out |
| `any` that holds everything | an `enum` of what it may be, or an interface |

## Open {#generics.open}

- undecided: generic aliases (`type Grid[T] = [..][..]T`).
