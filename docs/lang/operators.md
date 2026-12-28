# Operators {#operators}

Level: beginner. Read first: [variables](#variables).

Arithmetic, comparison, logic, bitwise operators, compound assignment and
casts. Both sides of a binary operator have the same type: there are no
implicit conversions.

## Precedence {#operators.precedence}

Highest to lowest:

| # | Group | Operators | Notes |
|---|---|---|---|
| 1 | postfix | `f(x)` `a[i]` `a.b` | |
| 2 | power | `**` | right-associative |
| 3 | unary | `-a` `~a` | |
| 4 | cast | `as` | |
| 5 | multiplicative | `*` `/` `%` `@` | `@` is matrix multiply |
| 6 | additive | `+` `-` | |
| 7 | shift | `<<` `>>` | |
| 8 | bitwise and | `&` | |
| 9 | bitwise xor | `^` | |
| 10 | bitwise or | `\|` | |
| 11 | comparison | `==` `!=` `<` `<=` `>` `>=` | non-associative |
| 12 | logical not | `not` | |
| 13 | logical and | `and` | |
| 14 | logical or | `or` | |
| 15 | debug probe | `?` | see [the probe](variables.md#variables.probe) |

Unlike C, bitwise operators bind tighter than comparison, so `m & k != 0`
means `(m & k) != 0`.

Assignment (`=`, `+=`, ...) is a statement, not an expression:
`if x = 5 { }` is a syntax error.

### Values side by side {#operators.order}

The two sides of an operator, the arguments of a call, the items of a
literal and the parts of an interpolated string are computed from left to
right. One may not change a variable that one before it just reads (the
variable itself, a field or an item of it): the reader could not tell
which value is meant. Name one of them first. A computed value (`n * 10`)
is there before the next one runs, and another field may change.
`x op= v` reads `x` before `v` is computed, so `v` may not change `x`.

```mete
fn inc(n: mut i64) -> i64 {
	n += 1
	n
}

fn main() {
	let mut n := 1
	// print(n + inc(n))        // ERROR: `n` changes after it is read in the same expression
	// print("{n} {inc(n)}")    // ERROR: `n` changes after it is read in the same expression
	// n += inc(n)              // ERROR: `n` changes after it is read in the same expression
	let before := n
	print(before + inc(n))      // 3
	print(n * 10 + inc(n))      // 23
}
```

The receiver of a method has the
[same rule](structs.md#structs.receiver-args).

## Arithmetic {#operators.arithmetic}

| Operator | Meaning |
|---|---|
| `+` `-` `*` | add, subtract, multiply |
| `/` | divide; on integers it truncates toward zero |
| `%` | remainder; it takes the sign of the left side |
| `-a` | negate |
| `**` | power |

```mete
fn main() {
	let a := 17
	let b := 5
	print(a + b)                // 22
	print(a - b)                // 12
	print(a * b)                // 85
	print(a / b)                // 3
	print(a % b)                // 2
	print(-a)                   // -17
	print(b ** 3)               // 125

	let x := 17.0
	let y := 5.0
	print(x / y)                // 3.4
	print(y ** 0.5)             // 2.23606797749979
	// let bad := a / x     // ERROR: i64 / f64, use a cast
}
```

### Power {#operators.power}

`**` is the power operator. It binds tighter than unary minus and groups
right to left, as in math: `-b ** 2` is `-(b ** 2)` and `2 ** 3 ** 2` is
`2 ** (3 ** 2)`.

For integers, a negative exponent is a panic: `2 ** -1`.

`^` is xor, not power. `b ^ 2` gives a warning that asks whether `b ** 2`
was meant.

With a constant exponent the compiler rewrites the power: `x ** 2` becomes
`x * x`, `x ** 0.5` becomes `sqrt(x)`.

Because `**` is a token, pointer dereference cannot be a prefix `*p`
(`**p` would be ambiguous); it is the postfix `p.*`.

```mete
fn main() {
	let b := 5
	print(-b ** 2)              // -25
	print(2 ** 3 ** 2)          // 512
}
```

### Division by zero {#operators.div-zero}

Integer division by zero panics, in every mode. Float division by zero
follows IEEE 754: the result is `inf`, `-inf` or `nan`.

### Overflow {#operators.overflow}

Integer overflow is checked and panics, in `--dev` and in `--release`,
like an index out of range. A shift by an amount outside `0..bits`
follows the same rule.

The build modes ([modes](../tools/build-test.md#build-test.build)):

| Mode | Overflow |
|---|---|
| `dev` (`--dev`, the default) | checked: panic |
| `release` (`--release`) | checked: panic |
| `fast` (`--fast`) | not checked: wraps around |

`[build] release = "fast"` in `mete.toml` makes `--release` a `fast`
build. Inside any build, `@checks(false)` turns the checks off for one
block.

The compiler leaves out a check that the code above it shows cannot fail;
no program's meaning changes
([what it uses](../tools/build-test.md#build-test.checks)).

Explicit wrapping, saturating and checked arithmetic lives in the std
math module (`math.wrapping_add`, ...), not in extra operators. Use it
where wrapping is what the code means, as in hashes.

```mete
fn main() {
	let mut level: u8 = 250
	// level = level + 10   // PANIC: integer overflow (--dev and --release)
	level = level + 5
	print(level)                // 255
}
```

With `--release=fast`, `level + 10` above wraps around to `4`.

### Floats and fused multiply-add {#operators.fma}

In `--release`, `a * b + c` and `a * b - c` on floats may be computed as
one fused multiply-add. It rounds once instead of twice, so the result can
differ from `--dev` in the last bit. `--dev` computes every operation on
its own. `@fuse(false)` keeps a block exact in every mode.

## Comparison {#operators.comparison}

`==` `!=` `<` `<=` `>` `>=` give a `bool`.

Comparisons do not chain: write `0 < a and a < 100`.

```mete
fn main() {
	let a := 17
	let b := 5
	print(a == b)               // false
	print(a != b)               // true
	print(a < b)                // false
	print(a <= b)               // false
	print(a > b)                // true
	print(a >= b)               // true
	// let r := 0 < a < 100         // ERROR: use `0 < a and a < 100`
}
```

## Logic {#operators.logic}

`and`, `or` and `not` take `bool` operands. There are no "truthy" values:
`if a` with `a: i64` is an error.

`and` and `or` short-circuit: the right side runs only when it is needed.

`not` binds looser than `==`: `not a == b` is `not (a == b)`.

```mete
fn main() {
	let a := 17
	let b := 5
	let t := true
	let f := false
	print(t and f)              // false
	print(t or f)               // true
	print(not t)                // false
	print(a > 0 and a < 100)    // true
	print(not (a % 2 == 0))     // true
	print(not a == b)           // true
}
```

## Bitwise {#operators.bitwise}

`&` `|` `^` `~` `<<` `>>` take integers only. Bits shifted out are lost.
`>>` on a signed integer keeps the sign (arithmetic shift).

```mete
fn main() {
	let m: u8 = 0b1100_1010
	let k: u8 = 0b0000_1111
	print(m & k)                // 10
	print(m | k)                // 207
	print(m ^ k)                // 197
	print(~m)                   // 53
	print(m << 2)               // 40
	print(m >> 2)               // 50
	print(-16 >> 2)             // -4
	print(m & k != 0)           // true
}
```

## Compound assignment {#operators.compound}

Every arithmetic and bitwise operator has a compound form: `+=` `-=` `*=`
`/=` `%=` `**=` `<<=` `>>=` `&=` `|=` `^=`. There is no `++` or `--`: use
`c += 1`.

```mete
fn main() {
	let mut c := 10
	c += 5
	c -= 3
	c *= 2
	c /= 4
	c %= 4
	c **= 3
	print(c)                    // 8

	let mut bits: u8 = 0b0000_0001
	bits <<= 3
	bits |= 0b0000_0001
	bits &= 0b0000_1000
	bits ^= 0b1111_1111
	bits >>= 1
	print(bits)                 // 123
}
```

## Casts: `as` {#operators.cast}

There are no implicit conversions. Every conversion is written with `as`.

| Conversion | Result |
|---|---|
| int to float | the nearest value |
| float to int | truncates toward zero; out of range saturates; `nan` gives 0 |
| int to a smaller int | keeps the low bits |
| `bool` to int | `true` is 1, `false` is 0 |
| int to `bool` | not allowed: write `n != 0` |

```mete
fn main() {
	let a := 17
	let b := 5
	print(7 as f64)                     // 7.0
	print((a + b) as f64 / 2.0)         // 11.0
	print(3.99 as i64)                  // 3
	print(1e30 as i32)                  // 2147483647
	print((0.0 / 0.0) as i32)           // 0
	let wide: i64 = 300
	print(wide as u8)                   // 44
	print(true as u8)                   // 1
	// let back := 1 as bool        // ERROR: use `n != 0`
}
```

## Where a statement ends {#operators.newline}

A statement ends at the newline unless the line ends with an operator. So
a line that ends with `+` continues on the next line, and a line that
starts with `- b` is a statement of its own.

An expression statement that only computes a value (operators, literals,
names, field reads, casts) and drops it is a warning. For a line that
starts with `-`, the help says to end the line above with the operator
instead. A call's value may be dropped.

```mete
fn main() {
	let a := 17
	let b := 5
	let joined := a +
		b
	print(joined)               // 22
	// let split := a
	// 	- b                 // WARNING: the value of this expression is not used
}
```

## Edge cases {#operators.edges}

```mete
fn main() {
	print(-7 / 2)                       // -3
	print(-7 % 2)                       // -1
	print(-2 ** 2)                      // -4
	print(2 ** 3 ** 2)                  // 512
	print(-8 >> 1)                      // -4
	print(1.0 / 0.0)                    // inf
	print(-1.0 / 0.0)                   // -inf
	print(5.5 % 2.0)                    // 1.5
	print((3.99 as i64) + (-3.99 as i64))       // 0
	print(1e30 as i64)                  // 9223372036854775807
	print(f64.NAN as i64)               // 0
	print(300 as u8)                    // 44
	print(true as i64 + 1)              // 2
	print("Z" < "a")                    // true
	print((1, "b") == (1, "b"))         // true
	let xs := [1, 2, 3]
	print(2 in xs and not 5 in xs)      // true
}
```

## Not here {#operators.not}

| Looked for | In Mete |
|---|---|
| `++`, `--` | `i += 1` |
| `c ? a : b` | `if c { a } else { b }` |
| `&&`, `\|\|`, `!` | `and`, `or`, `not` |
| `//` for whole division | `/` of integers is whole, toward zero; the floor: `math.floor(a / b)` of floats |
| `a <=> b` | `a.cmp(b)`, an `Order` |
| `??`, `?.` | `x else y`, `if let v := x { v.a }` |
| `===` | `==` compares what values hold, everywhere |
| an operator of one's own name | a method; the operators there are can be given to a type ([operators of a type](#interfaces.operators)) |
