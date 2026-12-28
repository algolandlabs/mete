# std.fmt and how values are written {#std-fmt}

A value becomes text inside a string: `"{x}"`, with options after a colon,
`"{x:8.2}"`. That is the language's own ([interpolation](#str.interpolation),
[format options](#str.format)) and needs no import. This page says how
every kind of value is written and what each option does to it, and then
what `std.fmt` adds: `fmt.Builder`, which puts a long text together piece
by piece, and the helpers for a type that formats itself.

```mete
const fmt := @import("std").fmt

fn main() {
	let price := 1234.5
	print("[{price:10.2}]")                     // [   1234.50]
	print("{255:x} {255:08b} {-7:04}")          // ff 11111111 -007

	let mut b := fmt.Builder.new()
	for word in ["a", "b", "c"] {
		b.write(word)
		b.write_char('-')
	}
	print(b.done())                             // a-b-c-
}
```

## How each kind of value is written {#std-fmt.values}

`print(x)` and `"{x}"` write the same text.

| Value | Written |
|---|---|
| an integer | decimal: `-42` |
| a float | the shortest digits that read back as the same number, always with a point or an exponent: `1.0`, `0.1`, `1e21`, `1e-7`; `nan`, `inf`, `-inf`, `-0.0` |
| `bool` | `true`, `false` |
| `char` | the character: `a` |
| `str` | the text as it is |
| `?T` | the value, or `none` |
| an array, a slice | `[1, 2, 3]` |
| a tuple | `(1, "a")` |
| a map | `{"a": 1}` |
| a struct | `P{x: 1, y: 2}` |
| an enum, an error | `Shape.Dot`, `Shape.Circle(r: 1.5)` |

A string **inside** an array, a tuple, a map, a struct or a variant is
written in quotes; on its own it is not.

```mete
struct P {
	x: i32
	y: i32
}

enum Shape {
	Dot
	Circle(r: f64)
}

fn main() {
	let maybe: ?i32 = none
	let ages: map[str]i32 = {"ada": 36}
	print("{0.1 + 0.2} {1.0} {1e21}")           // 0.30000000000000004 1.0 1e21
	print("{maybe} {'a'} {true}")               // none a true
	print("{["x", "y"]} {(1, "a")} {ages}")     // ["x", "y"] (1, "a") {"ada": 36}
	print("{P{x: 1, y: 2}}")                    // P{x: 1, y: 2}
	print("{Shape.Dot} {Shape.Circle(1.5)}")    // Shape.Dot Shape.Circle(r: 1.5)
}
```

## The options {#std-fmt.options}

    {expr:[<][0][width][.precision][x|b|e]}

| Option | On | Does |
|---|---|---|
| `width` | anything | at least this many characters, spaces on the left |
| `<` | anything | the spaces go on the right |
| `0` | numbers | zeros instead of spaces, after the sign |
| `.precision` | floats | this many digits after the point, rounded |
| `x`, `b` | integers | hexadecimal (small letters), binary; no `0x`, no `0b` |
| `e` | floats | scientific: `1e2` |

```mete
fn main() {
	let n := -42
	let s := "héllo"
	print("[{n:6}] [{n:<6}] [{n:06}]")          // [   -42] [-42   ] [-00042]
	print("[{s:8}] [{s:<8}]")                   // [   héllo] [héllo   ]
	print("[{123456:3}]")                       // [123456]
	print("{2.5:.0} {3.5:.0} {2.675:.2}")       // 2 4 2.67
	print("[{255:6x}] [{255:08b}]")             // [    ff] [11111111]
	print("{100.0:e}")                          // 1e2
}
```

- A width counts characters, not bytes: `héllo` is five.
- A value wider than the width is written whole: a width never cuts.
- Text is put on the right like numbers; `<` puts it on the left. There is
  no centring.
- A precision rounds to the nearest; a tie goes to the even digit, as the
  float itself is (`2.5` is `2`, `3.5` is `4`; `2.675` is a little under
  it in binary, so `2.67`).
- `x` and `b` of a negative integer write its bits in its type's size:
  `-1 as i8` is `ff`, `-42` (an `i64`) is `ffffffffffffffd6`.

An option on a value it does not apply to is a compile error
([E0049](#E0049)), not something ignored:

```mete
fn main() {
	let s := "text"
	// print("{s:.2}")           // ERROR: a precision (`.n`) needs a float, found `str`
	// print("{s:08}")           // ERROR: `0` padding needs a number, found `str`
	// print("{7:.2}")           // ERROR: a precision (`.n`) needs a float, found `i64`
	print("{7 as f64:.2} {s[0..2]}")            // 7.00 te
}
```

## A type that writes itself {#std-fmt.own}

A type with `fn format(self) -> str` is written by it, in `print`, in
`"{x}"` and inside an array or another struct ([`Format`](#interfaces)).
With `fn format_spec(self, spec: fmt.Spec) -> str` it also takes options:
`spec` holds what was written after the colon (`width` and `precision`
are -1 when absent), and `spec.float(x)` and `spec.pad(text)` apply them.

```mete
const fmt := @import("std").fmt

struct Celsius {
	deg: f64

	fn format(self) -> str {
		"{self.deg:.1} °C"
	}

	fn format_spec(self, spec: fmt.Spec) -> str {
		let digits := if spec.precision < 0 { 1 } else { spec.precision }
		spec.pad("{fmt.fixed(self.deg, digits)} °C")
	}
}

fn main() {
	let t := Celsius{deg: 21.55}
	print(t)                                    // 21.6 °C
	print("[{t:12.2}]")                         // [    21.55 °C]
	print([t, t])                               // [21.6 °C, 21.6 °C]
}
```

A type with `format_spec` and no `format` is written as a struct when no
option is given.

## Building text {#std-fmt.builder}

`"{a}{b}"` makes a new string each time. In a loop that adds to one text,
`s = "{s}{piece}"` copies all of it at every turn; a `fmt.Builder` adds at
the end and gives the text once.

| Method | Adds |
|---|---|
| `b.write(s)` | the text `s` |
| `b.write_char(c)` | a character, any one |
| `b.write_byte(c)` | an ASCII byte (panics from 0x80: text stays UTF-8) |
| `b.write_int(n)` | `n` in decimal, without a string in between |
| `b.write_utf8(bytes)` | bytes that are whole UTF-8 characters (panics otherwise) |
| `b.len()`, `b.view()` | the bytes so far |
| `b.clear()` | empties it, keeping its memory |
| `b.done()` | the text; the builder is used up |

```mete
const fmt := @import("std").fmt

fn csv_line(cells: []str) -> str {
	let mut b := fmt.Builder.new()
	for i, cell in cells {
		if i > 0 {
			b.write_char(',')
		}
		b.write(cell)
	}
	b.done()
}

fn main() {
	print(csv_line(["id", "name", "age"]))      // id,name,age
	print(csv_line([]) == "")                   // true
}
```

`b.done()` takes the builder (`own self`): it cannot be written to after.
For a few pieces known at once, `"{a}, {b}"` or `parts.join(", ")` is
simpler.

## Helpers {#std-fmt.helpers}

| Function | Gives |
|---|---|
| `fmt.fixed(x, digits)` | `x` with that many digits after the point, at most 9; -1: as `"{x}"` |
| `fmt.pad(text, width, left)` | `text` with spaces up to `width` characters; on the right when `left` |
| `s.pad_start(w, fill)`, `s.pad_end(w, fill)` | a method of `str` ([str](#str)): padded with a character of your choice |

They are what `{x:.2}` and `{s:8}` do, for a precision or a width known
only when the program runs:

```mete
const fmt := @import("std").fmt

fn main() {
	let digits := 3
	let width := 6
	print(fmt.fixed(3.14159, digits))           // 3.142
	print("[{fmt.pad("ab", width, false)}]")    // [    ab]
	print("[{fmt.pad("ab", width, true)}]")     // [ab    ]
}
```

## Not here {#std-fmt.not}

| Looked for | Is |
|---|---|
| `printf("%d %s", a, b)`, `format!("{} {}", a, b)` | the values go inside the string: `"{a} {b}"` |
| `{}` with the values after | not in Mete: every `{}` holds its expression |
| `{:?}`, `%v`, `repr()` | `{x}` already writes structs, enums and arrays in full |
| `{:>8}`, `{:^8}` | right is the default, `<` is left; no centring |
| `{:+}`, `{:,}`, `{:#x}`, `{:X}` | none: write the sign, the separators, `0x` yourself; `s.upper()` for capitals |
| `{x:.2}` on an integer or a string | a float's option: `{x as f64:.2}`, a slice `s[0..2]` |
| `{x:{width}}` | `fmt.pad("{x}", width, false)`, `fmt.fixed(x, digits)` |
| a literal `{` | `\{` and `\}` |
| `sprintf`, `to_string()` | `"{x}"` is the string |
| `StringBuilder`, `strings.Builder` | `fmt.Builder` |
| parsing text into values | `s.parse_int()`, `s.parse_float()` ([str](#str)) |
