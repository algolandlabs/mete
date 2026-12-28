# std.bits {#std-bits}

`std.bits` counts and moves the bits of an integer. The operators
`& | ^ ~ << >>` are the language's own ([operators](#operators)). It works
on every integer type, and the type's width matters: `1 as u8` has 7
leading zeros, `1` (an `i64`) has 63.

```mete
const bits := @import("std").bits

fn main() {
	print(bits.popcount(0b0010_1100))           // 3
	print(bits.leading_zeros(1 as u8))          // 7
	print(bits.trailing_zeros(8))               // 3
	print(bits.rotate_left(0x81 as u8, 1))      // 3
	print("{bits.byte_swap(0x1122_3344 as u32):x}")     // 44332211
}
```

| Call | Gives |
|---|---|
| `bits.popcount(x)` | how many bits are set |
| `bits.leading_zeros(x)` | the zero bits above the highest set one |
| `bits.trailing_zeros(x)` | the zero bits below the lowest set one |
| `bits.rotate_left(x, k)` | the bits moved left by `k`, those that leave coming back at the right |
| `bits.byte_swap(x)` | the bytes in the other order: little endian to big endian and back |

Each is one or two machine instructions.

## Flags, powers of two {#std-bits.use}

```mete
const bits := @import("std").bits

const READ := 1
const WRITE := 1 << 1
const RUN := 1 << 2

fn main() {
	let mut mode := READ | WRITE
	print(mode & WRITE != 0)                    // true
	mode &= ~WRITE
	print(mode)                                 // 1
	print(mode & RUN != 0)                      // false

	let n := 1000
	print(bits.popcount(n) == 1)                // false
	print(1 << (64 - bits.leading_zeros(n - 1)))    // 1024
	print(63 - bits.leading_zeros(n))           // 9

	// The indexes of the set bits.
	let mut x := 0b1010_0100
	let mut at: [..]i64
	while x != 0 {
		at.append(bits.trailing_zeros(x))
		x &= x - 1
	}
	print(at)                                   // [2, 5, 7]
}
```

In order: a flag is set, cleared and tested; `n` is a power of two when it
has one bit; the next power of two; the whole part of the logarithm base
2.

## Edge cases {#std-bits.edges}

| Case | What happens |
|---|---|
| `leading_zeros(0)`, `trailing_zeros(0)` | the width of the type: 64 for an `i64`, 16 for a `u16` |
| `popcount(-1)` | 64: the bits as they are in memory |
| `rotate_left(x, -1)` | to the right by one; `k` counts modulo the width |
| `1 << 64`, a shift by the width or more | panic: shift amount out of range |
| `-8 >> 1` | -4: a signed number keeps its sign |
| `byte_swap(x)` of a `u8` | `x` |

## Not here {#std-bits.not}

| Looked for | Is |
|---|---|
| `x.count_ones()`, `bin(x).count("1")`, `__builtin_popcount` | `bits.popcount(x)` |
| `clz`, `ctz`, `__builtin_ctzll` | `bits.leading_zeros(x)`, `bits.trailing_zeros(x)` |
| `rotate_right(x, k)` | `bits.rotate_left(x, -k)` |
| `x.to_be_bytes()`, `struct.pack`, reading a number out of bytes | `std.encoding.binary` ([encoding](#std-encoding)) |
| a set of many bits | `std.collections` |
| `x ^ y` as a power | `x ** y`; `^` is xor |
| printing in base 2 or 16 | `"{x:b}"`, `"{x:x}"` |
