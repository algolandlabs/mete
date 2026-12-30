# The Mete guide {#guide}

Mete on one page, for an AI model (or a person in a hurry) who knows
other languages and must write correct Mete on the first try. Every rule
here is the spec's (the pages of `docs/lang`). Details
of a library item: `mete doc NAME` (`mete doc std.fs`, `mete doc
dynarray.append`, `mete doc '#guide.errors'`).

Statically typed, compiled: ownership without lifetimes or GC,
compile-time code instead of macros; no classes, exceptions or `null`.

## Syntax {#guide.syntax}

- A file is a module. `fn main()` is the entry. A file with no `main`
  is a script: its top-level statements run in order. A file whose
  top-level statements are all `let`s and that declares functions or
  types is not a script: those `let`s are globals.
- A newline ends a statement; `;` only joins two on one line.
- A line continues when it ends with a binary operator (also `and` /
  `or`), `,`, `.`, `..`, `=`, `:=`, a compound assignment, `->` or `=>`;
  when inside `(` `)` / `[` `]` / a string's `{…}`; or when the next
  line starts with `.` (method chains) or `else`.
- A line starting with an operator does NOT continue the one above:
  `- b` is a statement of its own (and a warning, W0009).
- Inside `{}`, items (fields, variants, literal entries) are separated
  by newlines, or commas on one line; a trailing comma is allowed.
- Braces are always required; no parentheses around conditions.
- Comments: `// line`, `/* block, /* nested */ */`, `/// doc` (for the
  next declaration). Identifiers are ASCII letters, digits, `_`.
- A `{` starting a statement opens a block; in an expression it is a map.
- Debug probe: `expr ?` prints `[file:line:col] expr → value (type)` in
  `--dev`, is removed in `--release` (the expression still runs), never
  changes the value. Lowest precedence: `let m := n + 10 ?` probes
  `n + 10`; `(b * 2 ?) + a` probes inside. It is NOT error propagation.

Keywords (reserved everywhere, never a name): `fn` `let` `mut` `own`
`const` `pub` `struct` `enum` `error` `interface` `if` `else` `while`
`for` `in` `break` `continue` `return` `match` `try` `defer` `and` `or`
`not` `as` `extern` `export` `true` `false` `none` `undefined` `self`
`Self` `never`.

Contextual words (keywords only in one place, normal names elsewhere):
`test` / `bench` (top level: `test "name" { }`), `type` (top level:
`type Name = T`), `some` / `ok` / `err` (match patterns on `?T` / `E!T`),
`_` (patterns, `let _ :=`, `for _ in`).

Predeclared (no import): `print`, `len`, `panic`, `assert`,
`breakpoint`, `context`, and the built-in types.

| Function | Does |
|----------|------|
| `print(v)` | any value and a newline to stdout |
| `len(x)` | items of an array/slice/map; **bytes** of a `str`; `i64` |
| `panic(msg)` | stops the task (a bug, not an error); type `never` |
| `assert(cond)` | panics when false, in every mode; shows sub-values |
| `breakpoint()` | pauses under a debugger; no-op in `--release` |

## Variables and constants {#guide.variables}

```mete {.fragment}
let a := 10                 // immutable, inferred i64
let b: i32 = 10             // immutable, typed
let mut c := 0              // mutable
let x: f64                  // assigned exactly once later
let mut z: f64              // zero-initialized
let mut y: f64 = undefined  // uninitialized on purpose (only with `let mut`)
const MAX: i64 = 1_000      // computed at compile time
let mut p, q := 1, 2        // `mut` applies to every name
p, q = q, p                 // swap
```

- `let` declares, `=` only assigns: assigning an undeclared name is an
  error. `:=` declares with inference; `name: T = v` with a type.
- Unused variable, or `let mut` never changed: a warning. Integer types
  never mix implicitly: `i64 + i32` is an error.
- Limits are type members: `u8.MAX`, `i64.MIN`; floats have `MAX`,
  `MIN`, `MIN_POSITIVE`, `EPSILON`, `INFINITY`, `NEG_INFINITY`, `NAN`.
- Globals: a top-level `let`. Only types made for sharing
  (`atomic.Atomic`, `atomic.Ring`) change inside one.

## Types {#guide.types}

Built-in: `i8` `i16` `i32` `i64` `i128` `isize`, `u8` `u16` `u32` `u64`
`u128` `usize`, `f16` `f32` `f64`, `bool`, `char` (a Unicode code point),
`str` (UTF-8, immutable), `any` (as `*any`: C's `void*`). Aliases: `int` =
`i64`, `uint` = `u64`, `float` = `f64`.

| Form | Meaning |
|------|---------|
| `[N]T` | fixed array: stack, copied on assignment |
| `[]T` / `[]mut T` | slice: a view (pointer + length), read-only / changeable items |
| `[..]T` | dynamic array: heap, grows, owned |
| `map[K]V` | hash map: heap, keeps insertion order |
| `?T` | optional: a `T` or `none` |
| `E!T` / `!T` | a `T` or an error of `E` / of any error type the body makes |
| `E!` / `!` | no value, but may fail |
| `*T` | raw pointer (no checks) |
| `(A, B)` | tuple; items `t.0`, `t.1` |
| `fn(A) -> B` | function value; `fn(mut A)`, `fn(own A)` are other types |
| `Name[T, ...]` | generic type instance |
| `never` | the type of what does not return (`panic`, `-> never`) |

Literals: `42` `1_000_000` `0xFF` `0b1010` `0o755` (default `i64`);
`3.14` `6.022e23` `1e-9` (default `f64`); a literal takes a written type
and must fit (`let x: u8 = 300` is an error); `true` / `false`;
chars `'a'` `'Ж'` `'\n'` `'\u{1F600}'`.

Casts: no implicit conversions (one exception: an array turns into a
slice where a slice is expected). Every conversion is `as`:
float→int truncates and saturates (NaN → 0); int→smaller int keeps the
low bits; `true as u8` is 1; `n as bool` is an error (write `n != 0`);
`'A' as u32`, `66 as char`. Where a `u8` is expected an ASCII char
literal is that byte (`b == '{'`, `let nl: u8 = '\n'`).

`type Name = T` (`pub type` to export) is another name for the same
type. `const Vec3 := Vector[f64, 3]` names a type too.

## Operators {#guide.operators}

Precedence, high to low:

| # | Operators | Note |
|---|-----------|------|
| 1 | `f(x)` `a[i]` `a.b` | postfix (also `p.*`) |
| 2 | `**` | power, right-assoc: `-b ** 2` is `-(b ** 2)` |
| 3 | `-a` `~a` | unary |
| 4 | `as` | cast |
| 5 | `*` `/` `%` `@` | `@` = matrix multiply |
| 6 | `+` `-` | |
| 7 | `<<` `>>` | `>>` on signed keeps the sign |
| 8–10 | `&`, `^`, `\|` | bitwise; bind tighter than comparison |
| 11 | `==` `!=` `<` `<=` `>` `>=` `in` | non-associative: no chaining |
| 12 | `not` | `not a == b` is `not (a == b)` |
| 13–14 | `and`, `or` | short-circuit; operands must be `bool` |
| 15 | `expr ?` | debug probe (lowest) |

- Both sides of an arithmetic operator have the same type.
- Integer `/` truncates toward zero; `%` takes the left side's sign;
  integer division by zero panics; floats follow IEEE 754.
- Integer overflow panics in `--dev` and `--release`; it wraps only in
  `--fast` or under `@checks(false)`. Wrapping on purpose:
  `math.wrapping_add`, `saturating_*`, `checked_*`.
- `^` is xor (`b ^ 2` warns); `**` is power (integer: negative exponent panics).
- `f(n, inc(n))`, `n + inc(n)`, `"{n} {inc(n)}"` are errors when `inc`
  changes `n`: name one of the values first.
- Compound: `+=` `-=` `*=` `/=` `%=` `**=` `@=` `&=` `|=` `^=` `<<=`
  `>>=`. No `++` / `--`. Assignment is a statement, never a value.
- `..` binds looser than arithmetic: `1..n+1` is `1..(n+1)`. `x in xs`
  (array, slice), `k in m` (keys), `not k in m`. No truthiness.

## Control flow {#guide.control}

- `if c { } else if d { } else { }`; `if` is an expression (no `?:`):
  `let s := if n < 0 { -1 } else { 1 }` needs `else` and one type.
- `while cond { }` (also `while true`). No `do..while`, no `loop`.
- `for x in range_or_collection { }`; `for i, x in xs { }` (index, item);
  `for k, v in m { }`, `for k in m { }` (keys); `for ch in s { }`
  (characters); `for (a, b) in pairs { }`, `for i, (a, b) in pairs { }`.
- `for k := 0; k < n; k += 2 { }`: the counter is mutable and loop-local;
  each part may be empty (`for ; j < 3; { }`).
- Ranges `a..b` exclude `b`; one form; values (`let r := 0..10`). Open
  ranges (`a[2..]`, `a[..2]`, `a[..]`) only in slicing.
- The loop variable is immutable. A `for` borrows its collection: it
  cannot change inside the loop (loop over `0..len(xs)` to change items).
- `break`, `continue`, labels: `outer: for … { break outer }`.
- `match` is exhaustive (`_` for the rest), first arm wins, no
  fallthrough. Patterns: literals, `1, 2, 3`, ranges `4..10`, strings,
  enum variants with bindings, `some(v)` / `none`, `ok(v)` / error
  variants / `err(e)`, a constant of the matched type, `_`. No guards,
  no `@` bindings, no nested destructuring.
- A match arm is an expression or a block; in a statement `match`, also
  one assignment (`x += 1`). Used as a value, every arm gives a value.

## Functions {#guide.functions}

```mete
fn divmod(a: i64, b: i64) -> (i64, i64) {
	(a / b, a % b)                      // last expression is the value
}

fn solve(f: fn(f64) -> f64, lo: f64, hi: f64, tol: f64 = 1e-9) -> f64 {
	let mut a := lo
	let mut b := hi
	while b - a > tol {
		let mid := (a + b) / 2.0
		if f(a) * f(mid) <= 0.0 { b = mid } else { a = mid }
	}
	a
}

fn main() {
	let q, r := divmod(17, 5)
	let _, rem := divmod(9, 4)
	let root := solve(fn(x: f64) -> f64 { x * x - 2.0 }, 0.0, 2.0, tol: 1e-12)
	print("{q} {r} {rem} {root:.6}")    // 3 2 1 1.414214
}
```

- `fn name(params) -> T { body }`; no `->` returns nothing. Parameter
  types are always written; parameters are immutable; no overloading.
- The body's last expression is its value; `return` only leaves early.
- Required parameters by position; parameters with a default come last
  and are passed **by name only** (`tol: 1e-12`), in any order. A default
  is a compile-time constant; `at: str = @caller()` (the call's place)
  is the one exception.
- Closures: `fn(x: f64) -> f64 { x * k }` reads locals directly; stored
  or returned, it moves (or copies) what it uses.
- Tuples: `t.0`, `t.2.1`; `let a, b := t` unpacks; `t.0 = 5` on `let mut`.
- `@inline(true | always | false)` as a body's first line.
- Contracts ([contracts](#contracts)): `@requires(cond)` and
  `@ensures(cond)` (`@result`, `@old(e)`) as a body's first lines;
  `@invariant(cond)` as a loop body's first line or among a struct's
  fields. Checked in every mode unless proven; facts for the proof.
  In a contract only, `@forall(i in a..b, cond)`: checked in `--dev`
  only, the failing `i` shown; `@sum(i in a..b, e)`, the sum of an
  integer `e`, the same way.

## Strings {#guide.strings}

- `str`: immutable UTF-8, a shared reference-counted buffer. It
  **copies** (never moves); passing one costs nothing.
- Literals: `"x = {x}"` (interpolation, `\` escapes), `"""` multi-line
  `"""` (indentation up to the closing `"""` removed), `` `raw\{no}` ``
  (no escapes, no interpolation, may span lines, no backtick inside).
- Escapes: `\n` `\r` `\t` `\\` `\"` `\'` `\0` `\{` `\}` `\u{...}`.
  A literal brace in `"..."` is `\{` / `\}`.
- Format: `{expr:[<][0][width][.precision][x|b|e]}`: `{pi:.2}`,
  `{n:5}`, `{n:<5}`, `{n:05}`, `{n:x}`, `{n:b}`, `{v:e}`.
- No `+` on strings: join with interpolation `"{a}{b}"`; build in a loop
  with `fmt.Builder`; `xs.join(sep)` for a `[]str` / `[..]str`.
- `len(s)` and `s[i]` (a `u8`) count **bytes**; `s[a..b]` is a `str`
  sharing the bytes and must land on character boundaries (else PANIC);
  `for ch in s` walks `char`s; `s.char_count()` counts them.
- `==`, `<` compare content / bytes. `match` on string literals works.
- Methods (`mete doc str`): `split` / `lines` (`[..]str`), `split_iter` /
  `lines_iter` (lazy `SplitIter` / `LinesIter`), `cut` (`?(str, str)`),
  `find` (`?i64`), `trim`, `starts_with`, `contains`, `upper`, `lower`,
  `strip_prefix` (`?str`), `bytes()` (`[]u8`), `clone()`.
  `str.from_utf8(bytes)` may fail with a `Utf8Error`.

## Arrays, slices, maps {#guide.collections}

```mete
fn total(xs: []f64) -> f64 {           // takes any array as a slice
	let mut s := 0.0
	for x in xs { s += x }
	s
}

fn main() {
	let fixed := [1.0, 2.0, 3.0]            // [3]f64
	let mut dyn := [..][4.0, 5.0]           // [..]f64
	dyn.append(6.0)
	dyn.append_all(fixed[1..])
	let mut ages := {"ali": 30}             // map[str]i64
	ages["vali"] = 25
	let n := ages.get("nobody", default: 0)
	let mut empty: [..]str                  // an empty literal needs a type
	empty.append("x")
	print("{total(fixed)} {total(dyn)} {len(ages)} {n} {empty}")
	// 6.0 20.0 2 0 ["x"]
}
```

- `[1, 2, 3]` is a fixed array; `[..][1, 2]` or a written type makes a
  dynamic one. `[v; N]` is N copies (`N` known while checking types).
  `[]` alone has no type: write one (`let mut xs: [..]i64 = []`).
- Fixed and dynamic arrays pass as slices automatically (no copy).
- Indexes are checked in every mode; out of range PANIC; no negative
  indexes. `==` compares every item, across array shapes.
- Dynamic array: `append` (takes `own`), `append_all`, `pop` (the last item),
  `insert(i, v)`, `remove(i)` (returns nothing), `reserve`, `clear`,
  `truncate(n)`, `resize(n, v)`, `copy_from(src)` (same length or PANIC),
  `contains`, `sort` (`Ordered` items, stable), `sort_by(f)`,
  `split(i)` / `split_mut(i)` (two views), `clone`.
- While a view of a dynamic array is used, the array cannot change.
- Map: `m[k]` (PANIC if missing), `m[k] = v`, `m.get(k)` (`?V`),
  `m.get(k, default: d)`, `k in m`, `m.remove(k)` (returns nothing),
  `m.clear()`, `len(m)`. Keys: integers, `bool`, `char`, `str`, tuples of
  keys, `Hashable` structs, dynamic arrays of keys; never floats.
  `get` gives a copy.
- To change a map while walking it: `for k, v in m.clone() { m[k] = … }`.
- Multi-dimensional data: `std.nd` (`a[i, j]`, `a[1, ..]`, broadcasting,
  `a @ b`); small fixed matrices: `[4][4]f32`.

## Structs and enums {#guide.structs}

```mete
struct Vec2 {
	x: f64
	y: f64 = 0.0

	const ZERO := Vec2{x: 0.0, y: 0.0}

	fn new(x: f64, y: f64) -> Vec2 { Vec2{x: x, y: y} }
	fn len(self) -> f64 { (self.x ** 2 + self.y ** 2) ** 0.5 }
	fn scale(mut self, k: f64) { self.x *= k; self.y *= k }
	fn add(self, o: Vec2) -> Vec2 { Vec2{x: self.x + o.x, y: self.y + o.y} }
}

enum Shape {
	Circle(r: f64)
	Rect(w: f64, h: f64)
	Empty

	fn area(self) -> f64 {
		match self {
			Circle(r) => 3.14159 * r ** 2
			Rect(w, h) => w * h
			Empty => 0.0
		}
	}
}

enum Status: u8 { Ok = 0, NotFound = 4 }

fn main() {
	let mut v := Vec2.new(3.0, 4.0)
	v.scale(2.0)
	let w := v + Vec2{x: 1.0}               // `add` gives `+`
	let s := Shape.Rect(2.0, 3.0)
	let st := Status.from(4) else Status.Ok // int -> enum can fail
	print("{v.len()} {w.x} {s.area()} {st as u8} {Vec2.ZERO.x}")
	// 10.0 7.0 6.0 4 0.0
}
```

- `struct` holds fields, methods, constants: no `impl`, `class`,
  inheritance or constructors (`new` is a convention).
- `self` is written: `self` reads, `mut self` changes (only on a
  `let mut` value), `own self` consumes. No `self` → called on the type.
  An argument may not change what a `self` method is called on:
  `g.count(g.grow())` is an error, compute the argument first.
- Literal `T{field: v}`, any order; fields with defaults may be left
  out; a missing or unknown field is an error.
- Structs, enums, tuples, fixed arrays are values: `=` copies them unless
  they hold heap data (then it moves, see ownership). `==` compares
  field by field (or by the type's own `eq`).
- Methods only inside the type's own declaration: none can be added to
  `str`, `i64` or another module's type. A field, a method and a
  constant of one type cannot share a name.
- `enum` is both plain enum and tagged union. `Type.Variant` outside
  `match`, bare `Variant` inside. Payload by position: `Shape.Rect(2.0,
  3.0)`, `Rect(w, h)`; `_` skips one. Payload fields are reachable only
  by `match` / `if let`. Several variants in one arm bind nothing.
- `match self { Array(mut items) => items.append(v), _ => {} }`: `mut`
  binds a payload field in place.
- `enum E: u8 { A = 1 }` only for plain enums; enum→int `as`,
  int→enum `E.from(n)` (`?E`).

## Ownership and memory {#guide.ownership}

- Copy types: numbers, `bool`, `char`, `str`, fixed arrays,
  tuples, structs and enums made only of them. Move types: `[..]T`,
  `map`, `mem.Box`, anything holding them, and any type with `drop`.
- A move happens only by `let b := a` / `b = a`, `return`, storing into a
  field / collection / kept closure, or passing to an `own` parameter.
  After a move the old name is unusable (also "may have been moved" after
  an `if`). `x.clone()` is the explicit deep copy.
- Parameter modes: `x: T` reads (no copy, never takes), `x: mut T`
  changes the caller's value (the caller passes a `let mut` variable,
  no `&`), `x: own T` takes it (`append(mut self, x: own T)`).
- Reading an item or field out of something you do not own moves out of
  it: `let x := v[k]` with a move-type item is an error; use
  `v[k].clone()`, or `mem.take(x)` to move out and leave a zero value.
  A field of an owned local moves the whole local.
- Views (`[]T`, `[]mut T`, interface values) live only in locals,
  parameters and return values: never in a struct field or a collection.
  The compiler infers which argument a returned view comes from; no
  lifetime annotations exist.
- In a call, a `[]mut T` or `mut` array argument shares no items with
  another argument: an error when both come from one variable
  (`split_mut` gives two parts), a `--dev` check otherwise; builtins
  (`copy_from`) keep their own rules.
- Destructors: `fn drop(mut self)` (the `Drop` interface) runs once when
  the owner ends (block end, `return`, `break`, `try`, panic unwinding,
  reassignment, the holding container's release). Such a type moves,
  cannot be `.clone()`d, has no zero value. `x.drop()` is an error;
  `mem.drop(x)` ends it early. Fallible release: `fn close(own self) -> !`.
- Recursive types need `mem.Box[T]` (methods reach through it, the
  value is `b.*`). Graphs and trees: indexes into a `[..]Node`.
- `context.allocator = arena` lasts to the end of the block, for the
  functions it calls too (per task): `mem.Arena.new(n)`,
  `context.temp_allocator` + `mem.free_temp()`, your own `Allocator`.
- Raw layer: `*T`, `&x`, `p.*`, `p.x` (= `p.*.x`), `p.offset(i)`,
  `p.slice(n)`, `@ptr(addr)`, `@intFromPtr(p)`, `mem.alloc(T, n)` / `mem.free(buf)`.
  No ownership, no checks. There is no `unsafe` keyword.

## Optionals and errors {#guide.errors}

```mete
error ParseError {
	Empty
	BadDigit(pos: i64, ch: char)
}

fn parse(s: str) -> ParseError!i64 {
	if len(s) == 0 { return ParseError.Empty }
	let mut n := 0
	for i, ch in s {
		if ch < '0' or ch > '9' {
			return ParseError.BadDigit(i, ch)
		}
		n = n * 10 + (ch as i64 - '0' as i64)
	}
	n                                   // a plain i64 becomes E!i64
}

fn sum(items: []str) -> !i64 {
	let mut t := 0
	for s in items { t += try parse(s) }   // pass the error up
	t
}

fn main() -> ! {
	let a := parse("4x") else -1
	let b := parse("") else |e| {
		print("bad: {e}")               // bad: ParseError.Empty
		0
	}
	let msg := match parse("12") {
		ok(v) => "got {v}"
		Empty => "empty"
		BadDigit(pos, _) => "bad at {pos}"
	}
	let total := try sum(["1", "2"])
	print("{a} {b} {msg} {total}")      // -1 0 got 12 3
}
```

- A plain `T` turns into `?T` / `E!T` on return; nothing turns back
  without `try`, `else`, `if let` or `match`. `error Name { … }` is
  declared like an `enum`. `E!T` names the error type (libraries); `!T`
  collects every error the body makes (apps). `E!` / `!`: no value.
- `try expr`: on error, return it from this function (which must return
  an error union). A prefix keyword; postfix `?` is NOT this.
- `x else y`: fallback for `?T` and `E!T`; `y` is a `T` or leaves
  (`return`, `break`, `continue`, `panic(…)`, a block). `x else |e| y`
  names the error. Inside an `if` condition, parenthesize `(x else y)`.
- `if let v := x { } else { }`: `?T`, the success of `E!T`, or an enum
  variant (`if let Circle(r) := s`).
- `match`: `some(v)` / `none`; `ok(v)`, each error variant, or `err(e)`.
- An error union is never dropped silently: `save(p)` alone is an
  error; handle it or write `let _ := save(p)`.
- `==` works between `?T` and `T`, and `E!T` and an error value. `main`
  may return `!`: an error reaching it is printed, exit code 1.
- `defer stmt` runs at the end of the block (normal end, `return`,
  `break`, `try`, panic), in reverse order. There is no `errdefer`.
- `panic` / `assert` are bugs, not errors: they cannot be caught (except
  at a task boundary). A panic unwinds (drops, defers), then ends the
  task; in `main` the program exits with 101.

## Generics and compile time {#guide.generics}

```mete {.fragment}
fn max[T: Ordered](a: T, b: T) -> T { if a > b { a } else { b } }
fn first[N: i64](a: [N]f64) -> f64 { a[0] }        // value parameter
struct Stack[T] { items: [..]T }
let mut s: Stack[i64]              // explicit only when inference can't
let d := max[f32](1, 2)
const TABLE := build_table(1024)   // runs in the compiler
```

- `[T]` after a name declares compile-time parameters; `[T: Ordered]`
  checks the constraint at the signature, `[T]` alone checks at use;
  several: `[T: Ordered + Hashable]`; defaults: `[T = f64, N: i64]`.
- Each argument set compiles its own code (monomorphization).
- No `comptime` keyword: a function computing a `const` runs in the
  compiler (no I/O); an `if` / `for` over compile-time values is resolved
  / unrolled (`if T == f32 { … }`).
- Reflection: `@typeInfo(T)` (`kind`, `name`, `is_struct`, `is_enum`,
  `fields`, `variants`, `bits`, `signed`, `len`, `elem`, `key`, `value`),
  `@typeOf(x)`, `@typeName(T)`, `@sizeOf(T)`, `@field(v, name)` (also a
  place to assign), `@fieldDefault(T, name)`, `@compileError(msg)`, and for enums `@isVariant`,
  `@variantPayload`, `@variantInit`. No macros.

## Interfaces {#guide.interfaces}

- `interface Shape { fn area(self) -> f64 }`. Satisfied automatically by
  any type with those methods (Go style); `const _ :=
  @implements(Circle, Shape)` checks it. `Self` = the satisfying type.
- Static use: `fn f[T: Shape](xs: []T)` (one type per call, direct
  calls). Dynamic use: `s: Shape` (a view: pointer + vtable; read-only;
  `w: mut Writer` may call `mut self` methods). Store mixed types as
  `[..]mem.Box[Shape]`; `[..]Shape` is an error. For a closed set, an
  `enum` + `match` is simpler.
- Operators are methods with fixed names (`Add` `Sub` `Mul` `Div` `Rem`
  `Pow` `Neg`): `add sub mul div rem pow matmul neg`; `eq` gives `==`
  `!=`; `cmp` (an `Order`: `Less`, `Equal`, `Greater`) gives `<` `<=` `>`
  `>=`. Compound forms come free. `2.0 * v` uses `v.rmul(2.0)` (`radd
  rsub rmul rdiv rpow`). `a[i, j]` → `index`, `set_index`, `slice`.
- `for x in v` works on any type with `fn next(mut self) -> ?T`
  (`Iterator[T]`). A range, array, slice, `str` or map passes where an
  `Iterator[T]` is expected.
- Prelude (no import): `Format` (`format(self) -> str`: `"{x}"`,
  `print`), `FormatSpec` (`"{v:.3}"`), `Ordered`, `Equal`, `Hashable`
  (`hash(self) -> u64`), `Iterator`, `Drop`, `Allocator`, `AsView`,
  `Probe` (what `x ?` shows); `Number` `Integer` `Float` (built-in
  numbers only). Structs and tuples get `Equal` / `Hashable` / `Format`
  when every part has them.

## Modules and packages {#guide.modules}

```mete {.fragment}
const std := @import("std")
const math := std.math
const geo := @import("geometry.mete")      // a file, relative to this one
const pad := @import("./text").pad         // a package folder (has mete.toml)
const banner := @embed("banner.txt")       // []u8 built into the binary
pub const Vec2 := geo.Vec2                 // re-export
```

- One file = one module, used like a struct. No `import` statement, no
  `from`: `const` + `@import` + `.`. Imports must not form a cycle.
- Path: ends in `.mete` → a file; starts with `./` or `../` → a package
  folder; otherwise a package name (`"std"`, a `[dependencies]` entry,
  `"vendor/raylib"`). Never outside the package root.
- `pub` exports functions, types, constants, fields and methods;
  everything else is private to its file. A struct with a private field
  can only be built in its own module.
- A package is a folder with `mete.toml`; its root file is `lib.mete`,
  which re-exports its files (`pub const pad := @import("pad.mete")`).
- `@import("name.mete")` picks `name_<os>_<arch>.mete`, `name_<os>.mete`,
  `name_bsd.mete`, `name_unix.mete`, then `name.mete` for the target; before them
  `name_<profile>.mete` for a `[profile.x]` of the project.
- `mete.toml`: `[package]` (`name`, `version`, `entry`, `profile`),
  `[dependencies]`, `[[bin]]`, `[lib]`, `[profile.x]`, `[c]`, `[build]`.

## Testing {#guide.testing}

```mete {.fragment}
test "small primes" {
	assert(is_prime(2))
	assert(not is_prime(15))
	let n := try parse("97")           // an error fails the test
	assert(math.approx(sqrt(2.0), 1.4142135623730951))
}
bench "is_prime" { is_prime(1_000_003) }   // last value kept
```

- `test` / `bench` blocks only at the top level; they see private items;
  they are not compiled into `mete build`.
- One assertion, `assert(cond)`: a failure shows the sub-expressions'
  values. `test "x" panics "part" { }` expects a panic;
  `std.testing.tmp()` is the test's own folder. Floats: `math.approx(a, b, tol: …)`. Table tests: an array of
  tuples and a `for`. `?` probes in a test print only when it fails.

## C interop {#guide.c}

- `const c := @cImport("stdio.h", "math.h")` is a module of the
  headers' functions, structs (`c.tm`), enums and number macros.
- `extern fn strlen(s: *u8) -> usize` declares a C function; `extern fn
  f(…) { body }` is a Mete function with the C ABI (a callback);
  `extern struct` has C layout; `export fn` is a symbol of a library
  built with `mete build --lib` (`--python` adds a wrapper; a C header is
  written). Only C-compatible types cross.
- C `T*` is `*T`, `void*` is `*any` (any `*T` turns into it; `p as *T`
  back); a pointer that may be NULL is `?*T` (NULL is `none`).
- `s.c_str()` is a `*u8` valid to the end of the block; `str.from_c(p)`
  copies back. `mete.toml` `[c]`: `include`, `sources`, `link`, `flags`.

## Concurrency {#guide.concurrency}

No new syntax and no `async` / `await`: `std.task` and `std.par` on top
of closures and ownership.

- `par.map(xs, f)`, `par.each(xs, fn(z: mut f64) { … })`, `par.sum`.
- `let h := task.spawn(fn() -> T { … })`: the closure moves what it uses
  (no data races) and only reads it: change a `.clone()`, or a `Mutex`. `h.join()` gives the result or `task.Panicked(msg)`;
  a panic ends only its task. `task.join_all(handles)`, `task.thread(f)`
  (an OS thread), `task.blocking(f)`, `task.catch(f)`.
- `task.Channel[T].new(capacity: n)`: `send` (moves), `recv` (`?T`,
  `none` when closed), `close`, `for v in ch`, `task.select(…)`.
- `task.scope(fn(sc: task.Scope) { sc.spawn(…) })` waits for its tasks,
  so they may read local views; one writer per variable.
- Shared state: `task.Shared.new(task.Mutex[T].new(v))` / `task.Atomic`,
  copied with `.clone()`; `m.lock()` unlocks at block end. Also
  `RwLock`, `Condvar`, `Semaphore`, `WaitGroup`, `Once`, `OnceCell`.
- Plain blocking-looking I/O; the profile picks threads or green tasks.

## Profiles and targets {#guide.profiles}

- A profile (in `mete.toml` `profile = "…"` or `--profile`) picks the
  runtime: `app` (default: OS threads, blocking I/O), `server` (green
  tasks, event loop; `sched` `throughput` or `fair`), `bare` (no OS, no
  heap, no tasks), `web`, `wasi` and `wasip2` (WebAssembly). Custom:
  `[profile.x]` with `base = "bare"` and switches `os heap threads io
  panic float entry target link_script`.
- A profile never changes what code means; using what it lacks is a
  compile error. `@import("builtin").profile` is readable at compile time.
- Bare metal: top-level `let` globals, `-> never`, `export const`,
  `@section(".vectors", v)`, `pub fn on_panic(msg: str) -> never` (or
  `(msg: str, at: str)`, with the place).
- `web`: no `main`; `export fn`s are the exports, a `.js` glue is
  written, values are copied across. `--target <triple>` cross-compiles.

## Low level {#guide.lowlevel}

- `@checks(false)` turns off index and overflow checks to the end of the
  block; `@fuse(false)` forbids fused multiply-add there.
- `simd.Vec[f32, 8]` (lane-wise operators); `atomic.Atomic[T]` (`load`,
  `store`, `add`, `compare_exchange`, `order:` named, default `SeqCst`).
- `@asm[u64]("code", inputs: {"rax": a}, output: "rax", clobbers: […])`.
- `@naked` on the first line of an `extern fn`: the body is `@asm(code)`
  only, and the compiler adds no code of its own (no frame, no return).
- `@bitCast[u32](f)`, `@offsetOf(T, "field")`, `mem.Aligned[T, 64]`,
  `std.bits`. `mete lint --deny lowlevel` rejects all of this.
- GPU: `std.gpu` (WebGPU's shape, WGSL shaders; `mete doc std.gpu`), and
  kernels written in Mete, `@gpu fn` (`mete doc '#gpu'`).

## Builtins {#guide.builtins}

`@name(...)` is always the compiler's (plain functions like `print` have
no `@`): `@import` `@embed` `@cImport` (modules, file bytes, C headers);
`@sizeOf` `@alignOf` `@offsetOf` (layout); `@typeOf` `@typeName`
`@typeInfo` `@field` `@fieldDefault` `@compileError` `@implements` (compile time);
`@isVariant` `@variantPayload` `@variantInit` (enums); `@ptr`
`@intFromPtr` `@bitCast` `@section` `@asm` (raw); `@checks` `@fuse`
`@inline` `@naked` (attributes); `@caller` (a parameter default only); `@gpu`
(before `fn`); `@grad` (the derivative of a function).

## Common mistakes {#guide.mistakes}

| Habit from elsewhere | In Mete |
|----------------------|---------|
| `f()?` to propagate an error (Rust) | `?` is the debug probe; the value stays `E!T`. Write `try f()` or `f() else …` |
| `fn f() -> E!()` / `-> Result<(), E>` | a unit error union is `E!` (or `!`) |
| `bisect(f, 0.0, 1.0, 1e-9)` | defaults are named: `bisect(f, 0.0, 1.0, tol: 1e-9)`; required ones are never named |
| `let (mut a, b) := t` | no `mut` inside a pattern: `let mut a, b := t` (mut for all) |
| `some('+') =>`, `ok(Num(n)) =>` | only a name or `_` inside `some(…)` / `ok(…)`: `some(c) => match c { … }` |
| `m1 == m2` of maps, `for (a, b), v in m` | maps have no `==`; a key is not unpacked: `for key, v in m`, then `key.0` |
| `let a := { let b := f(); b + 1 }` | a block is no value: `{` in an expression begins a map. A function, or `if true { … } else { … }` |
| `m.lock().append(x)` | a guard needs a name: `let mut g := m.lock()` |
| `let xs := []` | an empty literal needs a type: `let mut xs: [..]i64 = []` or `let mut xs: [..]i64` |
| field `name` + method `name()` | one namespace per type: rename one (`get_name`) |
| a variable named `own`, `error`, `match`, `self`, `never` | all keywords; `type`, `test`, `ok`, `some` are fine as names |
| `let x := v[k]` on `[..][..]T` / `map[K][..]T` | moves out: an error; `v[k].clone()` |
| `let r := xs.remove(i)` | `remove` (array or map) returns nothing; read `xs[i]` first |
| `nums.join(",")` on numbers | `join` is only for `[]str` / `[..]str` (fixed: `xs[..].join`) |
| `0 < a < 10` | no chaining: `0 < a and a < 10` |
| `a + b` on strings | `"{a}{b}"` |
| `i++`, `x = y = 0`, `if x = 5` | `i += 1`; assignment is a statement |
| `if n { }`, `if ptr { }` | conditions are `bool`: `n != 0`; optionals use `if let` |
| `a / x` with `i64` and `f64` | no implicit conversion: `a as f64 / x` |
| `b ^ 2` for a power | `b ** 2`; `^` is xor |
| `s[i]` is a character, `len(s)` characters | bytes: `for ch in s`, `s.char_count()` |
| `x.drop()`, `free(x)` | values free themselves; `mem.drop(x)` to end early |
| changing `xs` inside `for x in xs` | loop over `0..len(xs)` |
| `struct W { part: []f64 }` | a view cannot be a field; store `[..]f64` or indexes |
| methods on `str` / `i64` (extension) | not allowed: write a function |
| `Status(4)`, `4 as Status` | `Status.from(4)` (`?Status`) |
| `save(path)` ignoring a `!` result | an error; `try`, `else {}` or `let _ := save(path)` |
| `x else y` inside `if` directly | parenthesize: `if (x else 0) > 3 { }` |
| `- b` on a new line to continue | end the line above with the operator |

## Commands {#guide.commands}

| Command | Does |
|---------|------|
| `mete run [FILE] [-- args]` | compile and run; run again with nothing changed, it starts at once |
| `mete build [FILE] -o out` | an executable; `--lib [--python]` a C library; `--object` its object, for another linker; `--target`, `--profile`, `--bin` |
| `mete check [FILE]` | errors only, nothing produced; `--checks` lists the run-time checks left and what is not known to leave each out |
| `mete test [WORDS]` | run `test` blocks: a path, or a part of a test's name |
| `mete bench [FILE]` | run `bench` blocks, optimized |
| `mete lint [--deny lowlevel]` | check plus lints |
| `mete fmt [PATHS] [--check]` | format in place (tabs, one layout) |
| `mete doc NAME` | docs: `mete doc std.fs`, `mete doc dynarray.append`, `mete doc '#guide.errors'`; `--check` checks a docs folder |
| `mete guide [TOPIC]` | this guide, or one section; `mete guide PACKAGE` the guide of a dependency in `mete.toml` (its `docs/guide.md`) |
| `mete explain E0062` | a diagnostic's page; a panic's by its message: `mete explain 'division by zero'` |
| `mete new NAME` | a project: `mete.toml` + `main.mete` |
| `mete bind DIR` | a package from a C library's `[bindings]` |
| `mete query`, `mete lsp`, `mete pgo`, `mete dump` | tools, language server, PGO, compiler views |

Modes (`--mode X` or its flag): `--dev` (the default but for `bench`:
checks, probes, leak report), `--release` (optimized, checks kept, probes
removed), `--fast` (optimized, overflow wraps).
