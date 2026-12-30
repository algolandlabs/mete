# Programs, variables and constants {#variables}

Level: beginner. Read first: [your first program](#first).

This page covers the shape of a program, comments, statements, variables,
constants, the primitive types, literals and the debug probe `?`.

## A program {#variables.program}

A program starts at `fn main`. `print` is a builtin: no import is needed.

```mete
fn main() {
	print("Hello, world!")      // Hello, world!
}
```

### Scripts {#variables.script}

A file without `main` is a script: its top-level statements run in order.
This is a complete file:

```mete
print("Hello, world!")          // Hello, world!
```

`mete run hello.mete` runs it. `mete build` wraps a script file into a
`main` automatically.

A file whose top-level statements are all `let`s and that also declares
functions, types, tests or benches is not a script: those `let`s are
globals.

## Comments {#variables.comments}

| Written | Kind |
|---|---|
| `// text` | single-line comment |
| `/* text */` | multi-line comment; it can be nested |
| `/// text` | doc comment: attaches to the next declaration; `mete doc` builds docs from it |

```mete
// Single-line comment.

/*
	Multi-line comment.
	/* Can be nested. */
*/

/// Doc comment: attaches to the next declaration.
fn main() {
	print("ok")                 // ok
}
```

## Statements {#variables.statements}

Semicolons are optional. A newline ends a statement. Several statements
on one line are separated by `;`.

```mete
fn main() {
	let a := 1; let b := 2
	print(a + b)                // 3
}
```

A line that ends with an operator continues on the next line; see
[where a statement ends](operators.md#operators.newline).

## Variables {#variables.let}

`let` declares a variable; `=` only assigns. Assigning to a name that was
never declared is a compile error, which catches typos like `cuont = 5`.

Variables are immutable by default: a `let` variable is set exactly once.
`let mut` makes a variable that can be reassigned. The type is inferred
from the value (`:=`) or written out (`: T =`).

| Written | Meaning |
|---|---|
| `let a := 10` | immutable, type inferred (`i64`) |
| `let b: i32 = 10` | immutable, explicit type |
| `let mut c := 10` | mutable, type inferred |
| `let mut d: i32 = 10` | mutable, explicit type |

```mete
fn main() {
	let a := 10
	let b: i32 = 10
	// a = 20               // ERROR: `a` is immutable

	let mut c := 10
	let mut d: i32 = 10
	c = 20
	d = 11
	// e = 5                // ERROR: `e` is not declared
	print(c)                    // 20
	print(d)                    // 11
	print(a)                    // 10
	print(b)                    // 10
}
```

### Deferred initialization {#variables.deferred}

An immutable variable may be declared without a value. It must then be
assigned exactly once before it is read; the compiler checks this.

```mete
fn main() {
	let a := 10
	let x: f64
	if a > 5 {
		x = 1.0
	} else {
		x = 2.0
	}
	// x = 3.0              // ERROR: `x` already assigned
	print(x)                    // 1.0
}
```

### Zero values and `undefined` {#variables.undefined}

A `let mut` declared without a value is zero-initialized. `mem.take` leaves
the same value behind.

| Type | Its zero value |
|---|---|
| numbers, `bool`, `char` | `0`, `0.0`, `false`, `'\0'` |
| `str`, `[..]T`, `map[K]V` | `""`, `[]`, `{}` |
| `?T` | `none`, also of a `T` that has no zero value |
| `[N]T`, a tuple, a struct | the zero value of each part; a field's default is not used |
| an enum | its first variant, with zero values in it |
| `mem.Box[T]`, a pointer, a function, a type with a destructor | none: give it a value at once |

`= undefined` skips initialization on purpose, for speed. It is only
allowed with `let mut`. Reading the variable before it is assigned is
undefined behavior; `--dev` checks for it.

```mete
fn main() {
	let mut z: f64              // zero-initialized
	let mut y: f64 = undefined  // deliberately uninitialized
	y = 2.0
	z += 1.0
	print(z)                    // 1.0
	print(y)                    // 2.0
}
```

### Several names at once {#variables.multiple}

One `let` can declare several names from several values. `mut` applies to
every name in the list. Several names can be assigned at once, which
swaps values without a temporary.

```mete
fn main() {
	let mut p, q := 1, 2
	p, q = q, p
	print(p)                    // 2
	print(q)                    // 1
}
```

### Unused variables {#variables.unused}

An unused variable is a warning in `--dev`, not an error in `--release`.
A `let mut` variable that is never mutated gets a warning that says to
remove `mut`.

## Constants {#variables.const}

`const` is evaluated at compile time. It has the same shape as `let`:
`const NAME := value` or `const NAME: T = value`. A `let` is a runtime
value that never changes after it is set.

Three words to learn: `const`, `let`, `let mut`.

```mete
fn main() {
	const PI := 3.14159265358979
	const MAX_N: i64 = 1_000
	print(MAX_N)                // 1000
	print(PI > 3.0)             // true
}
```

## Primitive types {#variables.types}

| Group | Types |
|---|---|
| signed integers | `i8` `i16` `i32` `i64` `i128` `isize` |
| unsigned integers | `u8` `u16` `u32` `u64` `u128` `usize` |
| floats | `f16` `f32` `f64` |
| other | `bool` `char` `str` |

Aliases: `int` is `i64`, `uint` is `u64`, `float` is `f64`. A `char` is
one Unicode code point (a `u32`).

```mete
fn main() {
	let i: int   = -42
	let u: u8    = 255
	let f: float = 2.5
	let ok: bool = true
	let ch: char = 'Ж'
	let name: str = "Mete"
	print(i)                    // -42
	print(u)                    // 255
	print(f)                    // 2.5
	print(ok)                   // true
	print(ch)                   // Ж
	print(name)                 // Mete
}
```

Integer types of different kinds do not mix implicitly: `i64 + i32` is an
error. Convert with `as` (see [casts](operators.md#operators.cast)).

### Limits {#variables.limits}

The limits of the number types are members of the type, constants of that
type:

| Types | Members |
|---|---|
| every integer type | `MIN`, `MAX` |
| `f16`, `f32`, `f64` | `MAX`, `MIN` (the lowest finite), `MIN_POSITIVE` (the smallest normal), `EPSILON`, `INFINITY`, `NEG_INFINITY`, `NAN` |

```mete
fn main() {
	print(u8.MAX)               // 255
	print(i8.MIN)               // -128
	print(i64.MIN < 0)          // true
	print(f64.INFINITY > f64.MAX)   // true
}
```

## Literals {#variables.literals}

| Literal | Example |
|---|---|
| decimal, `_` as a digit separator | `1_000_000` |
| hexadecimal | `0xFF` |
| binary | `0b1010_1010` |
| octal | `0o755` |
| float, with exponent | `2.5`, `6.022e23`, `1e-9` |

An integer literal is an `i64` and a float literal an `f64` by default.
With an explicit type, the literal takes that type. A literal that does
not fit its type is a compile error.

```mete
fn main() {
	let big  := 1_000_000
	let hex  := 0xFF
	let bin  := 0b1010_1010
	let oct  := 0o755
	let sci  := 6.022e23
	let tiny := 1e-9
	print(big)                  // 1000000
	print(hex)                  // 255
	print(bin)                  // 170
	print(oct)                  // 493
	print(sci > 1e23)           // true
	print(tiny < 1.0)           // true

	let half: f32 = 1.5
	let small: u8 = 200         // 200 fits in u8
	// let bad: u8 = 300    // ERROR: 300 does not fit in u8 (at compile time)
	print(half)                 // 1.5
	print(small)                // 200
}
```

## The debug probe `?` {#variables.probe}

`expr ?` prints the expression in `--dev` mode: file, line and column, the
expression's text, its value and its type. It has exactly one form: no
labels, no conditions. For a conditional probe use a normal `if`.

In `--release` the probe is removed, but the expression is still
evaluated. A probe does not change the value, so it can sit inside an
expression. It has the lowest precedence of all operators: it probes the
whole expression on its left.

```mete
fn main() {
	let n: i64 = 14
	let m := n + 10 ?           // in --dev: [file:line:col] m = n + 10 → 24 (i64)
	let t := (m + n ?) * 2      // probes m + n only
	m ?
	print(t)                    // 76
}
```

A type with a `fn probe(self) -> str` says itself what is shown of its values, on
their own and inside others; a failed `assert` asks it too. A type that holds a
secret hides it so, and its `format` hides it from `print`:

```mete
struct Token {
	text: str

	fn probe(self) -> str {
		"Token(…)"
	}
}

struct Session {
	user: str
	token: Token
}

fn main() {
	let s := Session{user: "ann", token: Token{text: "s3cret"}}
	s ?                         // in --dev: … → Session{user: "ann", token: Token(…)} (Session)
}
```

A field that is named itself, as `s.token.text ?`, is shown.

To pause under a debugger, call the builtin `breakpoint()`; it is a no-op in
`--release`.

`?` is not used for error propagation: that is `try`
(see [errors](errors.md#errors)). `?T` in a type means optional.

## Edge cases {#variables.edges}

```mete
fn sign(n: i64) -> str {
	let s: str
	if n < 0 { s = "-" } else { s = "+" }       // given once on each way
	s
}

fn main() {
	let x := 1
	{
		let x := "inner"                        // a new name, to the end of the block
		print(x)                                // inner
	}
	print(x)                                    // 1
	// let x := 2                               // ERROR: `x` is already declared in this scope
	print("{sign(-3)}{sign(3)}")                // -+
	let mut a, b := 1, 2
	a, b = b, a + b                             // the right side first, then both
	print("{a} {b}")                            // 2 3
	print(i64.MAX)                              // 9223372036854775807
	print((255 as u8) as i8)                    // -1
	let half := 1.0 / 3.0
	print(half)                                 // 0.3333333333333333
	print(0.1 + 0.2 == 0.3)                     // false
	print(f64.NAN == f64.NAN)                   // false
	// let y: i64
	// print(y)                                 // ERROR: `y` is not declared
}
```

## Not here {#variables.not}

| Looked for | In Mete |
|---|---|
| a second `let` of one name in one block (Rust) | another name, or `let mut` |
| `null`, `nil`, `undefined` as a value | `none`, only in a type that says so: `?T` |
| a variable without a value | `let mut x: T` is the zero of its type; `let x: T` is given once, before it is read |
| `var`, `auto`, `x := 1` alone | `let mut`, `let` |
| `static` | a top-level `let`; to change it, `std.atomic` |
| numbers that turn into each other | `x as f64` |

## Open {#variables.open}

- undecided: whether lossless integer widening such as `i32 -> i64` is
  allowed implicitly.
