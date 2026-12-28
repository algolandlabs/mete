# std.big {#std-big}

`std.big` is whole numbers of any size and exact fractions. `mete doc
std.big` lists every item.

```mete
const big := @import("std").big

fn main() -> ! {
	print(big.factorial(30))                    // 265252859812191058636308480000000
	print(big.Int.from(2) ** 100)               // 1267650600228229401496703205376
	let third := big.Rat.new(big.Int.one(), big.Int.from(3))
	print(third + third)                        // 2/3
	print((third + third).to_decimal(5))        // 0.66667
	print(try big.parse_rat("0.1") + try big.parse_rat("0.2"))   // 3/10
}
```

| You want | Take |
|---|---|
| an `Int` from a number, from text | `Int.from(n)`, `big.parse("123", 10)` (base 2 to 36) |
| back | `n.to_i64()` (`none` when it does not fit), `n.to_f64()`, `"{n}"`, `n.to_str(16)` |
| `+ - * / % ** < ==` | the operators, between two `Int`s |
| number theory | `gcd`, `lcm`, `pow_mod`, `mod_inverse`, `sqrt`, `big.is_probable_prime(n)` |
| bits, bytes | `shl`, `shr`, `bit_and`, `big.from_bytes_be`, `n.to_bytes_be()` |
| a fraction | `Rat.new(n, d)`, `big.parse_rat("2.5")`, `Rat.from_f64(x)` |

An `Int` is a value like any number: every operation makes a new one.

## Edge cases {#std-big.edges}

| Case | What happens |
|---|---|
| `n + 1` | does not compile: `n + big.Int.one()`, `Int.from(1)` |
| `/` and `%` of a negative | towards zero, as `i64`: `-7 % 2` is `-1`; `mod_floor` is never below zero for a positive divisor |
| division by zero, `Rat.new(n, 0)` | panics |
| `Rat.from_f64(0.1)` | the exact value of that float, not 1/10: read `"0.1"` with `parse_rat` |
| `big.parse("12x", 10)` | `BigError.Invalid(pos: 2, text: "12x")` |
| secret keys | `std.crypto` instead: the time these take tells about the numbers |

There is no type of decimal numbers with a fixed number of digits. For
money keep an `i64` of the smallest unit, or a `Rat`.
