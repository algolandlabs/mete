# Built-in functions {#builtin-functions}

Five functions are part of the language: no import, no module. Everything
else comes from `std`.

## print {#fn.print}

    print(value)

Writes the value and a line break to standard output. Any value prints:
a `str` as its text, a number as written, a collection as `[1, 2, 3]`, a
struct by its fields, or by its own `format` when it has one (the
prelude's `Format` interface).

```mete
fn main() {
	print("salom")              // salom
	print([1, 2, 3])            // [1, 2, 3]
	let n := 7
	print("n = {n}")            // n = 7
}
```

## len {#fn.len}

    len(x) -> i64

How many items a collection has: a fixed array, a slice, a dynamic array,
a map (its entries), and the bytes of a `str` (not its characters: a
character may take several bytes; `s.char_count()` counts those).

```mete
fn main() {
	print(len([10, 20, 30]))    // 3
	print(len("hé"))            // 3
}
```

## panic {#fn.panic}

    panic(message) -> never

Stops the program with the message and where it happened. For what should
not happen; what can be expected (a file missing, text that does not
parse) is an error value instead. A panic unwinds: destructors and
`defer` run.

```mete
fn half(n: i64) -> i64 {
	if n % 2 != 0 {
		panic("{n} is odd")
	}
	n / 2
}

fn main() {
	print(half(4))              // 2
	// half(3)                  // PANIC: 3 is odd
}
```

## assert {#fn.assert}

    assert(condition)

Panics when the condition is false. In tests and in `--dev` the message
shows the condition and the values of its parts.

```mete
fn main() {
	let total := 2 + 2
	assert(total == 4)
	// assert(total == 5)       // PANIC: assert(total == 5) failed
}
```

## breakpoint {#fn.breakpoint}

    breakpoint()

Stops in a debugger, if one is attached, in `--dev`; does nothing in
`--release`.

```mete {.skip}
fn main() {
	breakpoint()
}
```
