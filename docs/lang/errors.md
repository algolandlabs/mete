# Optionals and errors {#errors}

Level: intermediate. Read first: [enums](#enums), [functions](#functions).

Two types say "maybe no value":

| Written | Name | Holds |
|---|---|---|
| `?T` | optional | a `T`, or `none` |
| `E!T` | error union | a `T`, or an error of type `E` |
| `!T` | inferred error union | a `T`, or any error the body can return |
| `!` | | no value, but the call can fail |

The syntax this page adds, all of it:

| Syntax | Meaning |
|---|---|
| `?T`, `none` | optional type, the empty value |
| `E!T`, `!T` | error union types |
| `error Name { }` | error type declaration |
| `try expr` | pass the error up |
| `x else y` | fallback when there is no value |
| `if let p := x { }` | run a block when the pattern matches |
| `defer stmt` | run `stmt` when the block ends |

Everything else reuses `match`, `return` and `panic`.

## Optionals {#errors.optional}

`?T` is "a `T`, or nothing". `none` is the empty value. A plain `T`
becomes `?T` on return without a cast.

An optional is not its value: it must be unwrapped first, with `else`,
`if let` or `match`. It can be compared with `none`.

```mete
fn safe_div(a: f64, b: f64) -> ?f64 {
	if b == 0.0 {
		return none
	}
	a / b
}

fn main() {
	let q := safe_div(1.0, 0.0)
	print(q)                    // none
	print(q == none)            // true
	// let bad := q + 1.0       // ERROR: ?f64 is not f64, unwrap it first
}
```

Maps (`get`) and other library calls return optionals the same way:

```mete
fn main() {
	let ages := {"ali": 30}
	let age := ages.get("vali") else 0
	print(age)                  // 0
}
```

## Error types {#errors.declare}

An error type is declared like an enum, with `error` instead of `enum`.
Variants can carry data, so an error can say what went wrong.

`E!T` is "a `T`, or an error of type `E`". A plain `T` becomes `E!T` on
return, and an error value (`ParseError.Empty`) becomes `E!T` too.
Nothing turns back into `T` without `try`, `else`, `if let` or `match`.

An error value can be printed.

```mete
error ParseError {
	Empty
	BadDigit(pos: i64, ch: char)
}

fn parse_int(s: str) -> ParseError!i64 {
	if len(s) == 0 {
		return ParseError.Empty
	}
	let mut n: i64 = 0
	for i, ch in s {
		if ch < '0' or ch > '9' {
			return ParseError.BadDigit(i, ch)
		}
		n = n * 10 + (ch as i64 - '0' as i64)
	}
	n
}

fn main() {
	let r := parse_int("")
	print("{r}")                // ParseError.Empty
	print(parse_int("4x2"))     // ParseError.BadDigit(pos: 1, ch: 'x')
	// let bad := parse_int("1") + 1    // ERROR: ParseError!i64 is not i64, use try / else / if let / match
}
```

### Named and inferred error sets {#errors.inferred}

`E!T` names the error type: `try` inside such a function only accepts
errors of type `E`. `!T` lets the compiler collect every error type the
body can produce; a `match` on it must still cover all of them. Scripts
use `!T`; libraries use `E!T` so the API is explicit.

A function that returns no value but can fail is written `-> !`.

```mete
error ParseError {
	Empty
	BadDigit(pos: i64, ch: char)
}

fn parse_int(s: str) -> ParseError!i64 {
	if len(s) == 0 {
		return ParseError.Empty
	}
	let mut n: i64 = 0
	for i, ch in s {
		if ch < '0' or ch > '9' {
			return ParseError.BadDigit(i, ch)
		}
		n = n * 10 + (ch as i64 - '0' as i64)
	}
	n
}

fn parse_all(items: []str) -> ![..]i64 {
	let mut out: [..]i64
	for s in items {
		out.append(try parse_int(s))
	}
	out
}

fn check_positive(x: i64) -> ! {
	if x <= 0 {
		return ParseError.BadDigit(0, '-')
	}
}

fn main() {
	let all := parse_all(["1", "2"]) else return
	print(all)                                      // [1, 2]
	if let _ := check_positive(5) {
		print("positive")                           // positive
	}
}
```

## try {#errors.try}

`try expr`: if `expr` is an error, return that error from the current
function right away; otherwise give the value. The function must itself
return an error union. `try` is a prefix keyword; a postfix `?` is the
debug probe, not error handling.

```mete
error ParseError {
	Empty
}

fn parse_int(s: str) -> ParseError!i64 {
	if len(s) == 0 {
		return ParseError.Empty
	}
	7
}

fn twice(s: str) -> !i64 {
	let n := try parse_int(s)
	n * 2
}

fn main() {
	print(twice("x") else -1)   // 14
	print(twice("") else -1)    // -1
}
```

## else {#errors.else}

`x else y` handles both `?T` and `E!T`: if there is no value, use `y`.
The right side is either a value of type `T`, or it leaves the block:
`return`, `break`, `continue`, `panic(...)`, or a block `{ ...; return }`.
Inside an `if` condition, put `x else y` in parentheses.

```mete
fn find(xs: []i64, target: i64) -> ?i64 {
	for i, x in xs {
		if x == target {
			return i
		}
	}
	none
}

fn main() {
	let x := find([5, 7, 9], 9) else 0
	print(x)                    // 2
	let y := find([5, 7, 9], 4) else 0
	print(y)                    // 0
	let idx := find([5, 7, 9], 7) else return
	print(idx)                  // 1
	let must := find([5, 7, 9], 9) else panic("9 must be there")
	print(must)                 // 2
	if (find([1], 1) else -1) == 0 {
		print("first")          // first
	}
}
```

### Naming the error {#errors.else-binding}

`x else |e| y` names the error for the right side, so `y` may use `e`.
For an `E!T`, `e` is an `E`; for a `!T`, it is the union itself (as with
`err(e)` in a `match`). An optional has no error to name.

```mete
error ParseError {
	BadDigit(pos: i64, ch: char)
}

fn parse_int(s: str) -> ParseError!i64 {
	return ParseError.BadDigit(1, 'x')
}

fn main() {
	let m := parse_int("4x2") else -1
	print(m)                    // -1
	let m2 := parse_int("4x2") else |e| {
		print("not a number: {e}")  // not a number: ParseError.BadDigit(pos: 1, ch: 'x')
		-1
	}
	print(m2)                   // -1
}
```

### Errors are never dropped silently {#errors.unused}

An `E!T`, `!T` or `!` value cannot be thrown away: a call such as
`save(path)` alone as a statement is an error. Handle it (`try`, `else`)
or ignore it on purpose with `let _ := save(path)`.

```mete
fn fail() -> ! {
	return error_of()
}

error Oops {
	Bad
}

fn error_of() -> Oops {
	Oops.Bad
}

fn main() {
	fail() else {}
	let _ := fail()
	// fail()                   // ERROR: the error of `fail()` is ignored
	print("done")               // done
}
```

## if let {#errors.if-let}

`if let pattern := expr { }` runs the block when the pattern matches: a
value of a `?T`, the success value of an `E!T` (the error is ignored), or
an enum variant. An `else` branch runs otherwise.

```mete
enum Shape {
	Circle(r: f64)
	Rect(w: f64, h: f64)
}

fn half(x: f64) -> ?f64 {
	if x == 0.0 {
		return none
	}
	x / 2.0
}

fn main() {
	if let r := half(5.0) {
		print("result {r}")     // result 2.5
	} else {
		print("zero")
	}
	if let r := half(0.0) {
		print("result {r}")
	} else {
		print("zero")           // zero
	}
	let s := Shape.Circle(2.0)
	if let Circle(r) := s {
		print("circle with radius {r}")    // circle with radius 2.0
	}
}
```

### Changing the value inside {#errors.if-let.change}

`if let v := x` and `some(v)` give the value to read. To change it, put a new
one in its place, or take it out, change it and put it back; `mem.take`
leaves `none` there meanwhile.

```mete
const mem := @import("std").mem

struct Cell {
	n: i64
	next: ?mem.Box[Cell] = none
}

fn add_last(place: mut ?mem.Box[Cell], n: i64) {
	let mut cell := mem.take(place) else {
		place = mem.Box.new(Cell{n: n})         // it was empty
		return
	}
	add_last(cell.next, n)
	place = cell                                // back where it was
}

fn main() {
	let mut count: ?i64 = 3
	if let n := count {
		count = n + 1
	}
	print(count)                                // 4

	let mut first: ?mem.Box[Cell] = none
	add_last(first, 1)
	add_last(first, 2)
	if let c := first {
		print(c.n)                              // 1
		print(c.next != none)                   // true
	}
	// if let mut n := count { n += 1 }         // ERROR: `if let` does not bind a name with `mut`
}
```

An enum's field can be changed where it is: [`Full(mut n)`](#enums.match-mut).

## match {#errors.match}

Patterns for optionals: `some(v)` and `none`. Patterns for error unions:
`ok(v)` for the value (`ok` alone for an `E!`, which has none), and the error
variants by name. `err(e)` matches
every error and binds it whole, to hand it on: an `E` for an `E!T`; for a
`!T`, whose errors may be of several types, the union holding it.

A `match` must be exhaustive: a new error variant is a compile error at
every `match` that does not cover it.

```mete
error ParseError {
	Empty
	BadDigit(pos: i64, ch: char)
}

fn parse_int(s: str) -> ParseError!i64 {
	if len(s) == 0 {
		return ParseError.Empty
	}
	if s == "4x2" {
		return ParseError.BadDigit(1, 'x')
	}
	42
}

fn main() {
	let found: ?i64 = none
	let msg := match found {
		some(i) => "found at {i}"
		none => "not found"
	}
	print(msg)                  // not found
	let text := match parse_int("4x2") {
		ok(v) => "number {v}"
		Empty => "empty input"
		BadDigit(pos, ch) => "bad '{ch}' at {pos}"
	}
	print(text)                 // bad 'x' at 1
	let t2 := match parse_int("") {
		ok(v) => "number {v}"
		err(e) => "error {e}"
	}
	print(t2)                   // error ParseError.Empty
}
```

## defer {#errors.defer}

`defer stmt` runs `stmt` when the current block ends: at its normal end,
on `return`, on `break`, or on an error passed up by `try`. Several
defers run in reverse order.

```mete
error Fail {
	Negative
}

struct Resource {
	name: str

	fn open(name: str) -> !Resource {
		print("open {name}")
		Resource{name: name}
	}

	fn close(self) {
		print("close {self.name}")
	}
}

fn check_positive(x: i64) -> ! {
	if x <= 0 {
		return Fail.Negative
	}
}

fn use_two() -> ! {
	let a := try Resource.open("a")
	defer a.close()
	let b := try Resource.open("b")
	defer b.close()
	try check_positive(-1)
	print("never printed")
}

fn main() {
	use_two() else {}
	// prints, in order:
	print("end")
}
```

The program above prints `open a`, `open b`, `close b`, `close a`, `end`.

## main can fail {#errors.main}

`main` may return `!`. If it returns an error, the program prints the
error and exits with code 1. In `--dev` it also prints an error return
trace: every `try` the error passed through, with file, line and
function. In `--release` only the first line, `error: ...`, is printed.
A program with no I/O (`bare`, [profiles](profiles.md#profiles.bare))
keeps no trace: it would have nowhere to print it.

```mete {.fragment}
fn main() -> ! {
	let n := try parse_int("2x")
	print(n)
}
```

## Errors and panics {#errors.panic}

An error is a value the caller can handle (bad input, a missing file).
`panic` and `assert` are for bugs: they stop the task and cannot be
caught. `assert(cond)` panics when `cond` is false, in every mode.

A panic unwinds the task's frames on its way out: the values they own are
dropped and their `defer` statements run, as on a `return`. Then the task
ends: `join` sees the panic, and in `main` the program exits with code
101. A panic inside a `defer` that runs because of a panic ends the
program at once.

```mete
fn main() {
	let k := 3
	if k > 100 {
		panic("k is too large: {k}")
	}
	assert(k > 0)
	print("ok")                 // ok
	// assert(k > 100)          // PANIC: assertion failed
}
```

## Edge cases {#errors.edges}

```mete
error ReadError { Missing, Bad(line: i64) }

fn read(n: i64) -> ReadError!i64 {
	if n == 0 { return ReadError.Missing }
	if n < 0 { return ReadError.Bad(-n) }
	n
}

fn find(n: i64) -> ReadError!?i64 {             // may fail, and may find nothing
	if n > 100 { return none }
	try read(n)
}

fn check(n: i64) -> ReadError! {                // fails, or gives nothing
	try read(n)
}

fn steps() {
	defer print("last")
	defer print("first")
	for i in 0..2 {
		// It runs at the end of each turn.
		defer print("turn {i}")
	}
}

fn main() {
	let kept := read(0)                         // an error is a value like others
	print(kept)                                 // ReadError.Missing
	print(kept == ReadError.Missing)            // true
	print((read(5) else 0) == 5)                // true
	match find(200) {
		ok(v) => print(v else -1)               // -1
		err(e) => print(e)
	}
	print((find(7) else none) else 0)           // 7
	if let v := read(3) {
		print(v)                                // 3
	} else {
		print("failed")
	}
	check(1) else |e| { print(e) }
	let _ := check(-2)                          // left on purpose
	steps()
	// turn 0
	// turn 1
	// first
	// last
}
```

## Not here {#errors.not}

| Looked for | In Mete |
|---|---|
| exceptions, `throw`, `catch` | an error is a value the type shows: `return E.Bad`, `else \|e\|` |
| `f()?` | `try f()`; `x ?` is the debug probe |
| `unwrap()`, `!` | `x else panic("why")` |
| catching a panic | the end of a [task](#concurrency.panic): `task.catch(f)` |
| text as an error (`errors.New`, `anyhow!`) | an `error` with a field: `Bad(why: str)` |
| an error with a cause inside | a field that holds the other error's text, or `!T`, which keeps the error itself |
| `finally` | `defer`, destructors |

## Open {#errors.open}

- undecided: `errdefer` (as in Zig), a `defer` that runs only when the
  function returns an error. Destructors cover most of its uses.
