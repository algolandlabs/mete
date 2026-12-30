# Tests and benchmarks {#testing}

Level: intermediate. Read first: [functions](#functions), [errors](#errors).

Tests live next to the code they test, in the same file.

| Command | Runs |
|---|---|
| `mete test` | every test in the project |
| `mete test stats.mete` | the tests of one file |
| `mete test --filter "median"` | tests whose name contains `median` |
| `mete bench` | the benchmarks, always optimized |

The syntax this page adds, all of it:

| Syntax | Meaning |
|---|---|
| `test "name" { }` | a test |
| `bench "name" { }` | a benchmark |

Both are written only at the top level of a file. `test` and `bench` are
keywords only there; elsewhere they are normal names.

## Tests {#testing.test}

`test "name" { }` is a block that exists only under `mete test`. It is
not compiled into `mete build` at all, and `mete run` does not run it. A
test can see the private functions of its file, like any code in the
module.

There is one assertion, `assert(cond)`. A table-driven test needs no
special syntax: an array of cases and a loop.

Preconditions of a function are plain `assert`s at its top. A failed
`assert` inside the code under test fails the test too.

```mete
fn is_prime(n: i64) -> bool {
	if n < 2 {
		return false
	}
	for d := 2; d * d <= n; d += 1 {
		if n % d == 0 {
			return false
		}
	}
	true
}

test "small primes" {
	assert(is_prime(2))
	assert(is_prime(13))
	assert(not is_prime(1))
	assert(not is_prime(15))
}

test "primes table" {
	let cases := [(2, true), (9, false), (17, true), (21, false), (97, true)]
	for case in cases {
		let n, want := case
		assert(is_prime(n) == want)
	}
}

fn main() {
	let test := 7                           // a normal name outside the top level
	print(is_prime(test))                   // true
}
```

### Floats {#testing.floats}

Compare floats with a tolerance: `math.approx(a, b)`, or
`math.approx(a, b, tol: ...)`.

```mete
const math := @import("std").math

fn sqrt_newton(x: f64, tol: f64 = 1e-12) -> f64 {
	assert(x >= 0.0)
	if x == 0.0 {
		return 0.0
	}
	let mut g := x
	while math.abs(g * g - x) > tol * math.max(1.0, x) {
		g = (g + x / g) / 2.0
	}
	g
}

test "sqrt" {
	assert(math.approx(sqrt_newton(2.0), 1.4142135623730951))
	assert(math.approx(sqrt_newton(1e10), 1e5, tol: 1e-9))
	assert(sqrt_newton(0.0) == 0.0)
}

fn main() {
	print(math.approx(sqrt_newton(2.0), 1.4142135623730951))   // true
}
```

### Optionals and errors in tests {#testing.errors}

`==` works between `?T` and `T`: it is true when there is a value and it
is equal. It works between `E!T` and an error value too. So expected
values and expected errors are checked with `==`. The value of an `E!T` is
taken out first: `assert((try parse_int("42")) == 42)`.

A test body can use `try`: an error ends the test as failed and prints
the error return trace.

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

fn median(xs: []f64) -> ?f64 {
	if len(xs) == 0 {
		return none
	}
	let mut s := xs.clone()
	s.sort()
	let mid := len(s) / 2
	if len(s) % 2 == 1 { s[mid] } else { (s[mid - 1] + s[mid]) / 2.0 }
}

test "median" {
	assert(median([3.0, 1.0, 2.0]) == 2.0)
	assert(median([4.0, 1.0, 3.0, 2.0]) == 2.5)
	assert(median([]) == none)
}

test "parse and check" {
	let n := try parse_int("97")
	assert(n == 97)
}

test "parse errors" {
	assert(parse_int("") == ParseError.Empty)
	assert(parse_int("4x") == ParseError.BadDigit(1, 'x'))
}

fn main() {
	print(median([4.0, 1.0, 3.0, 2.0]) == 2.5)     // true
	print(parse_int("4x") == ParseError.BadDigit(1, 'x'))   // true
}
```

### What a failing test prints {#testing.output}

In tests, and in `--dev`, a failed `assert` shows the expression and the
values in it, the same way the `?` probe does: of variables, fields, items,
lengths and calls. Of `a and b` it is the side that failed. No
`assert_eq` family is needed. `?` probes inside a test print only when
that test fails.

```text
stats.mete
    ok   small primes    0.01 ms
    ok   primes table    0.01 ms
    fail median          0.03 ms
    ok   sqrt            0.02 ms

FAIL median (stats.mete:74)
    panic: assert(median([3.0, 1.0, 2.0]) == 2.0) failed
      at stats.mete:75:36
        median([3.0, 1.0, 2.0]) → 3.0

3 passed, 1 failed  in 240.3 ms
```

A failed precondition inside the code under test names the `assert`, its
place and the values, then where it was called from:

```text
FAIL negative sqrt
  assert(x >= 0.0) failed at stats.mete:39   (x → -1.0)
  called from stats.mete:...
```

### Leaks {#testing.leaks}

Tests run with a tracking allocator: a test that leaves memory allocated
through raw pointers fails with a leak report.

### Tests that expect a panic {#testing.panics}

`test "name" panics "part" { }` passes only when its body panics with a
message that holds `part`; it fails when it does not panic, or panics
with another message. `panics` is a word
only there; a `bench` cannot expect a panic.

```mete
fn div(a: i64, b: i64) -> i64 {
	a / b
}

test "dividing by zero panics" panics "division by zero" {
	print(div(1, 0))
}

fn main() {
	print(div(6, 3))            // 2
}
```

### A test's own folder {#testing.tmp}

`std.testing.tmp()` is a fresh, empty folder for the running test: made
on the first call, the same folder for every call in that test.
`mete test` removes it when the test passes and names it in the report
when the test fails. Outside `mete test` each call makes a new temporary
folder.

```mete
const std := @import("std")

test "writes a file of its own" {
	let dir := std.testing.tmp()
	std.fs.write_string("{dir}/note.txt", "hi") else {}
	assert(std.fs.exists("{dir}/note.txt"))
}

fn main() {
	print("ok")                 // ok
}
```

### Tests of firmware and kernels {#testing.bare}

A package whose profile is bare (firmware, a kernel: [profiles](profiles.md#profiles.bare))
is built for a machine the tests cannot run on. `mete test` builds its
tests for this machine instead, with the `app` profile: a parser or an
allocator is tested here, heap and all, as Rust's and Zig's tests are.
Only the files the tests reach are built, so a file of the board's own
code (its `@asm`) is left to tests on the board or an emulator.

    mete test core/fdt.mete         # a kernel's device tree reader, here

## Benchmarks {#testing.bench}

`bench "name" { }`: the body is run many times and timed. Benchmarks are
built with `--release` optimizations. The value of the last expression is
kept, so the optimizer cannot delete the work.

```mete
fn is_prime(n: i64) -> bool {
	if n < 2 {
		return false
	}
	for d := 2; d * d <= n; d += 1 {
		if n % d == 0 {
			return false
		}
	}
	true
}

bench "is_prime 1e6+3" {
	is_prime(1_000_003)
}

fn main() {
	print(is_prime(1_000_003))              // true
}
```

`mete bench` prints, per benchmark, the time, the allocations and the
bytes allocated per run:

```text
bench                  time/op      allocs/op   bytes/op
is_prime 1e6+3          1.21 µs      0           0 B
median of 1000         18.40 µs      1           7.8 KiB
```

Setup that should not be timed can, for now, be computed in a `const`,
which runs at compile time; reading it, `TABLE[i]`, copies nothing. Where that takes too many steps (E0065), do the
setup in the body, write a second `bench` of the setup alone, and take its
time off.

## Edge cases {#testing.edges}

- A test that returns an error (`try` in its body) fails and shows it.
- Every test runs in a process of its own: a global changed by one is as new
  in the next, and a panic or an endless loop (`--timeout`) stops only that
  one.
- Two tests may have the same name; a test sees the private names of its
  file.
- Tests are not in the program `mete build` makes, nor is what only they
  import.

## Not here {#testing.not}

| Looked for | In Mete |
|---|---|
| `assertEqual(a, b)`, `expect(a).toBe(b)` | `assert(a == b)`: a failure shows both sides |
| `beforeEach`, fixtures | a function the tests call; `defer` for the end |
| parameters of a test | a `for` over a list of tuples |
| mocks | an interface with a type of the test's own |
| a skipped test (`#[ignore]`) | `mete test --skip NAME` |
| snapshots | `testing.snapshot` ([std.testing](#std-testing.snapshot)), or [case tests](#build-test.cases), with `--bless` |

## Open {#testing.open}

- undecided: benchmark setup that is not timed (for now: compute the
  input in a `const`).
