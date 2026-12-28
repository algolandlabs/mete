# std.math {#std-math}

`std.math` is arithmetic beyond the operators: roots, logarithms and
angles for floats, rounding, and for integers the operations that wrap,
stop at the limit or say that they did not fit. The constants are
`math.PI`, `math.TAU` (a full turn, 2π) and `math.E`. `mete doc std.math`
lists every item.

```mete
const math := @import("std").math

fn main() {
	print(math.sqrt(2.0))                       // 1.4142135623730951
	print(math.max(3, 7))                       // 7
	print(math.clamp(15, 0, 10))                // 10
	print(math.round(2.5))                      // 3.0
	print(math.wrapping_add(250 as u8, 10))     // 4
	print("{math.PI:.4}")                       // 3.1416
}
```

`+ - * / % **`, the shifts and the bit operators are the language's own:
[operators](#operators).

## When a whole number does not fit {#std-math.overflow}

`a + b` that does not fit its type is a panic, `integer overflow`, in
every build. Where running past the end is what you mean, say which way:

| You want | Write | `250 + 10` in a `u8` |
|---|---|---|
| to be told at once (a mistake in the program) | `a + b` | panic |
| the low bits: a hash, a checksum, a counter that goes round | `math.wrapping_add(a, b)` | 4 |
| to stop at the limit: a volume, a colour | `math.saturating_add(a, b)` | 255 |
| to decide yourself | `math.checked_add(a, b)` | `none` |

Each has `_add`, `_sub` and `_mul`. Both sides have the same type, and so
has the result.

```mete
const math := @import("std").math

fn hash(s: str) -> u64 {
	let mut h: u64 = 14695981039346656037
	for b in s.bytes() {
		h = math.wrapping_mul(h ^ (b as u64), 1099511628211)
	}
	h
}

fn main() {
	let x: u8 = 250
	print(math.wrapping_add(x, 10))             // 4
	print(math.saturating_add(x, 10))           // 255
	print(math.checked_add(x, 10))              // none
	print(math.checked_add(x, 5))               // 255
	print(math.saturating_sub(3 as u8, 5))      // 0
	print(hash("mete") == hash("mete"))         // true

	// print(x + 10)                            // PANIC: integer overflow

	let total := math.checked_mul(3000000000, 4000000000) else {
		print("too large")
		return
	}
	print(total)
}
```

The program prints `too large` and ends there.

## Rounding {#std-math.round}

| Call | 2.5 | -2.5 | 1.2 | -1.2 |
|---|---|---|---|---|
| `math.floor(x)`: down | 2.0 | -3.0 | 1.0 | -2.0 |
| `math.ceil(x)`: up | 3.0 | -2.0 | 2.0 | -1.0 |
| `math.trunc(x)`: toward zero | 2.0 | -2.0 | 1.0 | -1.0 |
| `math.round(x)`: to the nearest, a half away from zero | 3.0 | -3.0 | 1.0 | -1.0 |

They give a float. For a whole number put `as i64` after: `as` alone cuts
toward zero, as `trunc` does. To round to some digits for a reader, use
the format: `"{x:.2}"`.

```mete
const math := @import("std").math

fn main() {
	print(math.floor(-1.5))                     // -2.0
	print(math.round(2.5) as i64)               // 3
	print(2.9 as i64)                           // 2
	print("{3.14159:.2}")                       // 3.14
	print(math.round(3.14159 * 100.0) / 100.0)  // 3.14
}
```

## Division of negative numbers {#std-math.div}

`/` cuts toward zero and `%` has the sign of the left side, as in C, Rust
and Go. `div_floor` and `mod_floor` round down, as Python's `//` and `%`
do; `mod_floor(i, n)` is always in `0..n`, which is what an index that
goes round needs.

```mete
const math := @import("std").math

fn main() {
	print(-17 / 5)                              // -3
	print(-17 % 5)                              // -2
	print(math.div_floor(-17, 5))               // -4
	print(math.mod_floor(-17, 5))               // 3
	print(math.mod_floor(-1, 10))               // 9
	print(math.gcd(12, 18))                     // 6
	print(math.lcm(4, 6))                       // 12
	print(math.isqrt(17))                       // 4
}
```

## Powers, logarithms, angles {#std-math.float}

These take an `f32` or an `f64` and give the same type. An integer is
converted first: `math.sqrt(n as f64)`. Angles are in radians.

```mete
const math := @import("std").math

fn main() {
	print(math.sqrt(16 as f64))                 // 4.0
	print(2.0 ** 0.5 == math.pow(2.0, 0.5))     // true
	print(math.log(math.E))                     // 1.0
	print(math.log10(1000.0))                   // 3.0
	print(math.log2(8.0))                       // 3.0
	let degrees := 90.0
	print(math.sin(degrees * math.PI / 180.0))  // 1.0
	print(math.atan2(1.0, 1.0) == math.PI / 4.0)    // true
	print(math.hypot(3.0, 4.0))                 // 5.0
	print(math.lerp(10.0, 20.0, 0.25))          // 12.5
	// print(math.sqrt(4))                      // ERROR: `i64` is not `Float`
}
```

`math.log` is the natural logarithm. `math.atan2(y, x)` takes `y` first.

## Comparing floats {#std-math.approx}

A float that was calculated is rarely exactly the one you expect:
compare with `math.approx(a, b)`, which allows a difference of 1e-9
relative to their size (absolute below 1.0). `tol:` sets another.

```mete
const math := @import("std").math

fn main() {
	print(0.1 + 0.2)                            // 0.30000000000000004
	print(0.1 + 0.2 == 0.3)                     // false
	print(math.approx(0.1 + 0.2, 0.3))          // true
	print(math.approx(100.0, 100.5, tol: 0.01)) // true
}
```

## Edge cases {#std-math.edges}

| Case | What happens |
|---|---|
| `math.sqrt(-1.0)`, `math.log(-1.0)`, `math.asin(2.0)` | `nan`: no panic |
| `math.log(0.0)` | `-inf` |
| `math.exp(1000.0)`, `1.0 / 0.0` | `inf`: a float never panics |
| `1 / 0`, `1 % 0` with integers | panic: division by zero |
| `nan == nan` | false; `x != x` is true only for a `nan` |
| `math.max(n, 1.0)`, `math.max(1.0, n)` with `n` a `nan` | 1.0, `nan`: the second one, since no comparison with a `nan` holds |
| `math.sin(math.PI)` | 1.2246467991473532e-16, not 0: `PI` is rounded |
| `math.abs` of the smallest `i64` | panic: integer overflow |
| `math.sign(0.0)`, `math.sign` of a `nan` | 0.0 |
| `math.clamp(x, lo, hi)` with `lo > hi` | panic |
| `math.isqrt(-1)` | panic |
| `math.gcd(0, 0)` | 0 |
| `(0.0 / 0.0) as i64` | 0 |
| `1e30 as i64`, `300.7 as u8`, `(-1.0) as u8` | the nearest value of the type: 9223372036854775807, 255, 0 |
| `300 as u8` from an integer | 44: the low bits, unchecked |

```mete
const math := @import("std").math

fn main() {
	let n := 0.0 / 0.0
	print(n)                                    // nan
	print(n == n)                               // false
	print(n != n)                               // true
	print(1.0 / 0.0)                            // inf
	print(math.log(0.0))                        // -inf
	print(1e30 as i64)                          // 9223372036854775807
	// print(math.clamp(1, 5, 2))               // PANIC: `lo` is greater than `hi`
}
```

## Not here {#std-math.not}

| Looked for | Is |
|---|---|
| `a +% b`, `&+`, `a.wrapping_add(b)` | `math.wrapping_add(a, b)` |
| `a.checked_add(b)`, `a.saturating_sub(b)`, `@addWithOverflow` | `math.checked_add(a, b)` (an optional), `math.saturating_sub(a, b)` |
| `i64::MAX`, `math.MaxInt64`, `INT_MAX` | `i64.MAX`, `i64.MIN`, `u8.MAX` |
| `abs(x)`, `max(a, b)`, `min(a, b)`, `sqrt(x)` alone | with the module's name: `math.abs(x)` |
| the largest item of a list | `std.stats.max` for floats, or a loop; `xs.sort()` and the last |
| `x.powi(2)`, `Math.pow`, `math.pow` | `x ** 2` |
| `math.isnan(x)`, `is_finite` | `x != x`; `x - x == 0.0` holds only for a finite number |
| `ln`, `log(x, base)` | `math.log(x)`; `math.log(x) / math.log(base)` |
| `math.radians`, `to_degrees` | `x * math.PI / 180.0`, `x * 180.0 / math.PI` |
| `sinh`, `cbrt`, `gamma` | `(math.exp(x) - math.exp(-x)) / 2.0`, `math.pow(x, 1.0 / 3.0)`; `std.stats.log_gamma` |
| numbers of any size, decimals for money | `std.big` |
| random numbers | [std.rand](#std-rand) |
| counting bits, rotating | [std.bits](#std-bits) |
| mean, median, distributions | [std.stats](#std-stats) |
| integrals, roots of equations | `std.calc` |
| matrices, vectors | `std.nd`, `std.vec` |
