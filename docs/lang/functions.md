# Functions {#functions}

Level: beginner. Read first: [variables](#variables), [control flow](#control).

There is one declaration form:

```mete {.fragment}
fn name(a: i64, b: i64) -> i64 {
	a + b
}
```

| Syntax | Meaning |
|---|---|
| `fn f(x: T) -> R { }` | a function |
| `fn f(x: T) { }` | a function that returns nothing |
| `-> (A, B)` | several return values, as a tuple |
| `tol: f64 = 1e-9` | a parameter with a default, passed by name |
| `f(1, 2, tol: 1e-12)` | a call: required by position, defaults by name |
| `fn(A, B) -> R` | a function type |
| `fn(x: T) -> R { }` (as an expression) | an anonymous function |
| `t.0`, `t.1` | a tuple item by position |
| `@inline(…)` | how a function is inlined |

Functions can be declared in any order; `main` may come first or last.
In script mode one file can mix `fn` declarations and top-level
statements.

## Declaring a function {#functions.declare}

Parameter types are always written. The return type goes after `->`;
without `->` the function returns nothing.

A body's value is its last expression, the same way `if` and `match`
blocks give a value. `return` is only needed to leave early. A body that
ends in a statement (a `let`, `x = 1`) while the return type is not empty
is an error: "missing return value".

There is no overloading: two functions with the same name in one scope
are an error. Use different names, or generics.

```mete
fn add(a: i64, b: i64) -> i64 {
	return a + b
}

fn greet(name: str) {
	print("hello")
	print(name)
}

fn square(x: f64) -> f64 {
	x * x
}

fn abs(x: i64) -> i64 {
	if x < 0 {
		return -x
	}
	x
}

fn fib(n: i64) -> i64 {
	if n < 2 { n } else { fib(n - 1) + fib(n - 2) }
}

fn main() {
	print(add(2, 3))            // 5
	greet("Mete")
	// hello
	// Mete
	print(square(1.5))          // 2.25
	print(abs(-7))              // 7
	print(fib(10))              // 55
}
```

## Parameters {#functions.params}

Parameters are immutable. Arguments are passed by value; because the
callee cannot change them, the compiler is free to pass large values by
reference behind the scenes, with no copy and no `&` at the call site.
A parameter that changes the caller's variable is written `mut`, and one
that takes the argument over is written `own` (both are described with
the memory model).

```mete
fn next(x: i64) -> i64 {
	// x += 1               // ERROR: parameter `x` is immutable
	let mut y := x
	y += 1
	y
}

fn main() {
	print(next(4))              // 5
}
```

## Several return values {#functions.tuples}

A function returns several values as a tuple, `-> (A, B)`. The caller
unpacks them with `let`, like `let p, q := 1, 2`; `_` discards a value.

A tuple's items are read by position, `t.0`, `t.1`, …, also in the middle
of an expression (`divmod(17, 5).1`, `t.2.1` for an item of an inner
tuple). An item out of range is a compile error. An item of a `let mut`
tuple is changed the same way as a struct field, `t.0 = 5`; without
`mut` that is a compile error.

```mete
fn divmod(a: i64, b: i64) -> (i64, i64) {
	(a / b, a % b)
}

fn min_max(a: f64, b: f64) -> (f64, f64) {
	if a < b { (a, b) } else { (b, a) }
}

fn main() {
	let q, r := divmod(17, 5)
	print(q)                    // 3
	print(r)                    // 2
	let _, rem := divmod(17, 5)
	print(rem)                  // 2
	let lo, hi := min_max(4.0, 1.5)
	print(lo)                   // 1.5
	print(hi)                   // 4.0
	let pair := divmod(17, 5)
	print(pair.0 - pair.1)      // 1
	print(divmod(17, 5).1)      // 2
	let mut t := (1, 2)
	t.0 = 5
	print(t.0)                  // 5
}
```

## Default and named arguments {#functions.defaults}

A default is written like a typed `let`: `tol: f64 = 1e-9`. Parameters
with a default come last.

One rule for arguments: required parameters are passed by position,
parameters with a default are passed by name (`tol: 1e-12`), in any
order. A call therefore never has unexplained trailing numbers, and
renaming a required parameter never breaks callers.

A default value must be a compile-time constant, like a `const`.
`fn f(xs: []i64 = make_list())` is an error: there are no shared mutable
defaults as in Python. The one exception is `at: str = @caller()`: it is
the place of each call that leaves it out (`file:line:col` in `--dev`,
`""` in `--release`), for a function that wants to say where its result
was made. `@caller()` is allowed nowhere else.

```mete
fn bisect(f: fn(f64) -> f64, lo: f64, hi: f64,
          tol: f64 = 1e-9, max_iter: i64 = 100) -> f64 {
	let mut a := lo
	let mut b := hi
	for _ in 0..max_iter {
		let mid := (a + b) / 2.0
		if b - a < tol {
			return mid
		}
		if f(a) * f(mid) <= 0.0 {
			b = mid
		} else {
			a = mid
		}
	}
	(a + b) / 2.0
}

fn cubic(x: f64) -> f64 {
	x ** 3 - 2.0 * x - 5.0
}

fn main() {
	let r1 := bisect(cubic, 2.0, 3.0)
	let r2 := bisect(cubic, 2.0, 3.0, max_iter: 50)
	print(r1 > 2.09 and r1 < 2.1)   // true
	print(r2 > 2.09 and r2 < 2.1)   // true
	// bisect(cubic, 2.0, 3.0, 1e-12, 50)   // ERROR: `tol` must be named
	// bisect(cubic, lo: 2.0, hi: 3.0)      // ERROR: `lo` is positional
}
```

## Functions as values {#functions.values}

A function is a value. Its type is written `fn(param types) -> return
type`. An anonymous function is written like a declaration without a
name, and can use local variables (a closure); the rules for keeping or
returning closures come with the memory model.

```mete
fn add(a: i64, b: i64) -> i64 {
	a + b
}

fn main() {
	let op: fn(i64, i64) -> i64 = add
	print(op(3, 4))             // 7
	let k := 10
	let plus_k := fn(x: i64) -> i64 { x + k }
	print(plus_k(5))            // 15
}
```

### mut and own in function types {#functions.value-params}

A function type may have `mut` parameters: `fn(mut f64)` changes the
caller's variable, like a `mut` parameter of a declared function
(`par.each(zs, fn(z: mut f64) { z *= 2.0 })` uses one).

A function type may also have `own` parameters: `fn(own Request) ->
Response` hands the argument over (the caller cannot use it after the
call) and the function drops it. A closure writes `fn(r: own Request) ->
Response { … }`, and a declared function with an `own` parameter can be
used as a value. `fn(T)`, `fn(mut T)` and `fn(own T)` are three different
types.

A function value taken by an `own` parameter may be kept by a closure:

```mete {.fragment}
fn wrap(mw: own Middleware, next: own Handler) -> Handler {
	fn(r: own Request) -> Response { mw(r, next) }
}
```

A function read out of a field or an array item is copied with
`.clone()` first.

## Inlining {#functions.inline}

`@inline(…)` as the first line of a function body says how the function
is inlined. It is a compile-time attribute like `@checks`:

| Attribute | Meaning |
|---|---|
| `@inline(true)` | inlined wherever it can be |
| `@inline(false)` | never inlined (rare: large code kept out of a hot loop) |

Anywhere else, or with another argument, it is an error. It changes the
code made, never what the program does.

```mete
fn twice(x: i64) -> i64 {
	@inline(true)
	x * 2
}

fn main() {
	print(twice(21))            // 42
}
```

## Probes on calls {#functions.probe}

A `?` probe after a call prints, in `--dev`, the call, its value and its
type: `root = bisect(cubic, 2.0, 3.0) → 2.094551481772214 (f64)`.

## Edge cases {#functions.edges}

```mete
fn fact(n: i64) -> i64 {
	if n < 2 { 1 } else { n * fact(n - 1) }     // may call itself, and what is declared below
}

fn apply(xs: []i64, f: fn(i64) -> i64) -> [..]i64 {
	let mut out: [..]i64
	for x in xs { out.append(f(x)) }
	out
}

fn adder(by: i64) -> fn(i64) -> i64 {
	fn(x: i64) -> i64 { x + by }                // keeps its own copy of `by`
}

fn bounds(xs: []i64) -> (i64, i64) {
	let mut lo, hi := xs[0], xs[0]
	for x in xs {
		if x < lo { lo = x }
		if x > hi { hi = x }
	}
	(lo, hi)
}

fn main() {
	print(fact(5))                              // 120
	print(apply([1, 2], fact))                  // [1, 2]
	print(apply([1, 2], adder(10)))             // [11, 12]
	let mut total := 0
	// let add := fn(x: i64) { total += x }     // ERROR: a closure cannot change `total`
	for x in [2, 3] { total += x }
	print(total)                                // 5
	let lo, hi := bounds([3, 1, 2])
	print("{lo} {hi}")                          // 1 3
	print(bounds([3, 1, 2]).1)                  // 3
}
```

## Not here {#functions.not}

| Looked for | In Mete |
|---|---|
| two functions of one name | one with a default, or two names; one body for several types: [generics](#generics) |
| any number of arguments (`*args`, `...`) | a slice: `fn sum(xs: []i64)`, called `sum([1, 2])` |
| a named function inside a function | a closure in a `let`, or a private function beside it |
| `async fn` | a plain function, in a [task](#concurrency) when something else should go on |
| a closure that changes a local around it | a `mut` parameter, a value given back; a task of a [scope](#concurrency.scope) may |
| decorators | a function that takes a function |
| a result that may be left without a look | an error union must be handled ([E0077](../errors/E0077.md)); another result of a call may be left, and nothing is said |
