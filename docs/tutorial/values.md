# Tutorial: values and variables {#tutorial}

Ten short pages that end with a whole program: `spend`, which keeps what you
spend in a file and says where the money went. Each page needs only the ones
before it. Put the examples in a file and run them with `mete run`, and change
them: that is how it stays.

## Names for values {#tutorial.let}

```mete
fn main() {
	let price := 12_000
	let count := 3
	print(price * count)                        // 36000
}
```

`let` gives a value a name, and `:=` finds the type by itself: here `i64`, a
whole number of 64 bits. `12_000` is `12000`, easier to read.

A name made with `let` keeps its value. One that changes says so:

```mete
fn main() {
	let mut total := 0
	total = total + 12_000
	total += 4_500
	print(total)                                // 16500
}
```

`:=` makes a name, `=` changes one there is.

## The types you meet first {#tutorial.types}

| Type | Holds | Written |
|---|---|---|
| `i64` | a whole number | `42`, `-7` |
| `f64` | a number with a point | `3.5` |
| `bool` | yes or no | `true`, `false` |
| `str` | text | `"bread"` |

Types do not mix by themselves. `as` turns one number into another:

```mete
fn main() {
	let total := 10_000
	let days := 3
	print(total / days)                         // 3333
	print(total as f64 / days as f64)           // 3333.3333333333335
	// print(total / 2.5)  // ERROR: i64 and f64
}
```

Dividing whole numbers gives a whole number: the rest is `total % days`.

## Showing values {#tutorial.show}

`{...}` in a text holds any expression, and how to write it after a `:`

```mete
fn main() {
	let part := 2.0 / 3.0
	print("{part:.2}")                          // 0.67
	print("{7 * 6} is {7 * 6 == 42}")           // 42 is true
}
```

While you look for a mistake, put `?` after an expression: `total * 2 ?` prints
the place, the expression and its value, and changes nothing.

## Try it {#tutorial.try}

A coffee costs 18 000 and you drink two a day. Print what a week costs, and
what one day is of a monthly pay of 5 000 000, in percent with one digit
after the point.

Next: [decisions and loops](#tutorial-control). The rules in full:
[variables](#variables), [operators](#operators).
