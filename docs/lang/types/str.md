# Strings {#str}

Level: beginner. Read first: [variables](#variables), [functions](#functions).

A `str` is UTF-8 text that cannot be changed: every method gives a new
value. `len(s)` counts its bytes. Its many methods (`split`, `trim`,
`find`, `replace`, `parse_int`, …) are written in Mete in the prelude:
`mete doc str.split` shows each. Two are built in: `bytes` and `c_str`,
at the end of this page.

`str` is the one string type for text.

## Literals {#str.literals}

Three literal forms, nothing else:

| Written | Escapes | Interpolation | Lines |
|---|---|---|---|
| `"..."` | yes | yes | one |
| `"""..."""` | yes | yes | many, indentation trimmed |
| `` `...` `` | no | no | many |

A literal is stored in the binary: it is never allocated and never freed.
A literal may hold any UTF-8 text. Identifiers are ASCII only: letters,
digits and `_`.

```mete
fn main() {
	let name := "Mete"
	let empty := ""
	let greeting: str = "Salom, dunyo!"
	print(greeting)             // Salom, dunyo!
	print(len(empty))           // 0
	print(name)                 // Mete
}
```

## Interpolation {#str.interpolation}

Every `"..."` and `"""..."""` literal interpolates: `{expr}` inside it is
replaced by the value of `expr`. Any expression fits inside the braces.
To write a literal brace, escape it: `\{` and `\}`.

```mete
fn main() {
	let x := 7
	let y := 3
	let name := "Mete"
	print("x = {x}")                    // x = 7
	print("{x} + {y} = {x + y}")        // 7 + 3 = 10
	print("hello, {name}!")             // hello, Mete!
	print("set: \{1, 2\}")              // set: {1, 2}
}
```

A string with interpolation is built at run time, so it allocates (with
the current allocator). A literal without `{}` never allocates.

### Format options {#str.format}

Options follow a `:` inside the braces:

    {expr:[<][0][width][.precision][x|b|e]}

That is the whole format language.

| Part | Meaning |
|---|---|
| `<` | left aligned (numbers are right aligned by default) |
| `0` | pad with zeros instead of spaces |
| `width` | at least this many characters |
| `.precision` | digits after the point |
| `x`, `b`, `e` | hexadecimal, binary, scientific |

```mete
fn main() {
	let pi := 3.14159265
	let n := 255
	print("{pi:.2}")            // 3.14
	print("[{pi:10.3}]")        // [     3.142]
	print("[{n:5}]")            // [  255]
	print("{n:<5}|")            // 255  |
	print("{n:05}")             // 00255
	print("{n:x}")              // ff
	print("{n:b}")              // 11111111
	print("{6.022e23:e}")       // 6.022e23
}
```

## Escapes {#str.escapes}

Backslash is the only escape character in the language.

| Escape | Meaning |
|---|---|
| `\n` | newline |
| `\t` | tab |
| `\"` | quote |
| `\\` | backslash |
| `\{`, `\}` | a brace, not interpolation |
| `\0` | zero byte |
| `\u{1F600}` | the Unicode code point, in hex |

```mete
fn main() {
	print("line 1\nline 2")
	print("a\tb" == "a	b")       // true
	print("she said \"hi\"")      // she said "hi"
	print("C:\\path")             // C:\path
	print(len("end\0"))           // 4
	print("\u{1F600}" == "😀")    // true
}
```

## Multi-line strings {#str.multiline}

`"""` starts a multi-line string. The indentation up to the closing `"""`
is removed from every line, so the text can be indented with the code.
Escapes and interpolation work as in `"..."`.

```mete
fn main() {
	let name := "Mete"
	let poem := """
		Line one
		  indented line
		Name: {name}
		"""
	print(poem == "Line one\n  indented line\nName: Mete\n")   // true
}
```

## Raw strings {#str.raw}

A string in backticks has no escapes and no interpolation: every
character is taken as written. It may span lines. It suits paths, regular
expressions, JSON and LaTeX. A raw string cannot contain a backtick; use
`"..."` for that.

```mete
fn main() {
	let path := `C:\Users\ali\data.csv`
	let re := `^\d{3}-\d{4}$`
	print(path)                 // C:\Users\ali\data.csv
	print(re)                   // ^\d{3}-\d{4}$
	print(`\frac{a}{b}`)        // \frac{a}{b}
}
```

## Characters {#str.char}

`char` is one Unicode code point (a `u32`), written in single quotes.
The escapes of strings work in it. `as` converts between `char` and an
integer.

```mete
fn main() {
	let c := 'a'
	let uz := 'ʻ'
	let nl := '\n'
	let ap := '\''
	print('A' as u32)           // 65
	print(66 as char)           // B
	print(c)                    // a
}
```

Where a byte (`u8`) is expected, an ASCII `char` literal is that byte:
`b == '{'`, `'0'..':' =>` in a `match` on bytes, `bytes.append('\n')`,
`let nl: u8 = '\n'`. A character outside ASCII is not one byte there: an
error.

```mete
fn main() {
	let nl: u8 = '\n'
	print(nl)                   // 10
	let b := "\{".bytes()[0]
	print(b == '{')             // true
	// let bad: u8 = 'ʻ'        // ERROR: not an ASCII character, not one byte
}
```

## Bytes and characters {#str.indexing}

`len(s)` and `s[i]` work in bytes: they are fast (O(1)). `s[i]` is a
`u8`. Slicing with a range gives a `str` that shares the bytes, no copy.
A slice must begin and end on character boundaries; this is checked at
run time. A `str` cannot be changed.

`for ch in s` walks the characters (`char`), not the bytes.

```mete
fn main() {
	let word := "oʻzbek"
	print(len(word))            // 7
	print(word[0])              // 111
	print(word[0..1])           // o
	// print(word[0..2])        // PANIC: 2 is in the middle of `ʻ`
	// word[0] = 'O'            // ERROR: str is immutable
	let mut chars := 0
	for ch in word {
		chars += 1
	}
	print(chars)                // 6
}
```

There is no `s[i]` for the i-th character: characters take one to four
bytes, so finding one means walking the text. Walk it with `for`, or take
all of them as an array with `std.unicode.utf8.chars(s)` when positions
are needed many times; `s.char_count()` counts them.

```mete
const utf8 := @import("std").unicode.utf8

fn nth(s: str, n: i64) -> ?char {
	let mut i := 0
	for ch in s {
		if i == n {
			return ch
		}
		i += 1
	}
	none
}

fn main() {
	print(nth("oʻzbek", 1))             // ʻ
	print(nth("ab", 5))                 // none
	let chars := utf8.chars("oʻz")
	print(chars)                        // ['o', 'ʻ', 'z']
	print(len(chars))                   // 3
	print(utf8.from_chars(chars[1..]))  // ʻz
	let ch := 'ʻ'
	print(len("{ch}"))                  // 2
}
```

Offsets that the string's own methods give (`s.find`, a regex match) are
byte offsets on a boundary: slicing with them is always right. An offset
past the end is a panic, as for an array:
`index 9 is out of bounds for a string of 7 bytes`.

Bytes that come from outside (a file, a socket) become a `str` through
`std.unicode.utf8.from_bytes(bytes)`, which fails with `Utf8Error` when
they are not UTF-8; `from_bytes_lossy` puts `�` in place of what is not.

## Comparison {#str.compare also=str.cmp}

`==` compares the content. `<` and the other orderings compare byte by
byte, and `a.cmp(b)` gives the same as an `Order`. A `match` can test string values.

```mete
fn main() {
	print("abc" == "abc")       // true
	print("abc" < "abd")        // true
	let name := "Mete"
	match name {
		"Mete" => print("that's us")
		"Zig", "Odin" => print("friends")
		_ => print("someone else")
	}
}
```

The order is that of the bytes, which is the order of the code points:
every capital of ASCII is before every small letter, and letters outside
ASCII come after `z`. It is the same on every machine and in every
locale, and it is what `sort()` of strings uses; it is not the order of a
dictionary. `a.eq_ignore_case(b)` compares without case; an order
without case is a `sort_by` over `a.lower()`.

```mete
fn main() {
	print("Z" < "a")            // true
	print("a" < "ab")           // true
	print("é" < "z")            // false
	let mut names: [..]str = ["olma", "Anor", "behi", "élan"]
	names.sort()
	print(names)                // ["Anor", "behi", "olma", "élan"]
	print("Mete".eq_ignore_case("METE"))    // true
}
```

## Joining {#str.join}

There is no `+` on strings. Interpolation is the one way to join, so a new
string is always visible where it is built. To build text in a loop, use
the std builder `fmt.Builder`.

```mete
fn main() {
	let greeting := "Salom!"
	let name := "Mete"
	let full := "{greeting} I am {name}."
	print(full)                 // Salom! I am Mete.
	// let bad := greeting + name   // ERROR: use "{greeting}{name}"
}
```

Pieces already in an array are joined by `parts.join(sep)`. Text that
grows in a loop goes into a `fmt.Builder`: `s = "{s}{piece}"` in a loop
copies the whole text every time round.

```mete
const fmt := @import("std").fmt

fn main() {
	let mut parts: [..]str
	for i in 0..3 {
		parts.append("n{i}")
	}
	print(parts.join(", "))     // n0, n1, n2

	let mut b := fmt.Builder.new()
	for i in 0..3 {
		b.write("n{i}")
		b.write_char(';')
	}
	print(b.done())             // n0;n1;n2;
}
```

A fixed array is joined through a slice: `["a", "b"][..].join("-")`.

## Sharing {#str.sharing}

A `str` is a pointer and a length into a shared buffer:

- literals point into the binary: never allocated, never freed;
- strings up to 23 bytes are stored inline: no heap at all;
- longer run-time strings share a heap buffer with a reference count; the
  buffer is freed when the last `str` using it goes away.

Because a `str` is immutable and cannot point to other values, sharing is
always safe and never forms a cycle. A `str` can be copied, stored and
passed freely; there is no move. Passing one to a function costs nothing
(parameters never take ownership). The count changes only when a `str` is
stored: `let b := a`, a struct field, a collection.

A substring shares the buffer too. `.clone()` gives it its own small
buffer, so the big one can go. For parsing with no copies, `s.bytes()`
gives a plain `[]u8` view.

```mete
fn main() {
	let n := 42
	let full := "a longer string, built at run time: {n}"
	let copy1 := full
	let copy2 := full
	print(copy1 == copy2)       // true
	let part := full[0..8]
	let owned := part.clone()
	print(owned)                // a longer
	print(full)                 // a longer string, built at run time: 42
}
```

## Methods {#str.methods}

String functions are methods: `s.upper()`. Every piece they give shares
the bytes of `s`. Offsets are in bytes, as `s.find` gives them.

| Method | Gives |
|---|---|
| `s.contains(sub)`, `s.starts_with(p)`, `s.ends_with(p)` | `bool` |
| `s.find(sub)` | `?i64`: the byte offset of the first `sub` |
| `s.trim()`, `s.trim_start()`, `s.trim_end()` | without the whitespace at the ends |
| `s.replace(old, new)` | every `old` replaced |
| `s.repeat(n)` | `s` `n` times |
| `s.upper()`, `s.lower()` | in another case |
| `s.parse_int()`, `s.parse_float()` | `?i64`, `?f64`: [numbers from text](#str.parse) |
| `s.split(sep)`, `s.lines()` | `[..]str`; empty pieces kept: `"a,,b"` gives three |
| `s.fields()` | the words between whitespace, no empty ones |
| `parts.join(sep)` | the strings of a `[]str` or `[..]str` as one |
| `s.split_iter(sep)`, `s.lines_iter()` | the same pieces one at a time to a `for`, no array |
| `s.cut(sep)` | `?(str, str)`: before and after the first `sep` |
| `s.rcut(sep)` | `?(str, str)` around the last `sep` |
| `s.is_ascii()` | every byte is ASCII (then `len(s)` counts characters) |
| `s.rfind(sub)` | `?i64`: the last `sub` |
| `s.find_from(sub, i)` | `?i64`: the first `sub` at or after byte `i` |
| `s.count(sub)` | how often; overlaps not counted |
| `s.char_count()` | characters (`len(s)` is bytes) |
| `s.strip_prefix(p)`, `s.strip_suffix(p)` | `?str`: `none` when `s` does not start / end so |
| `s.trim_prefix(p)`, `s.trim_suffix(p)` | `str`: `s` itself when it does not start / end so |
| `s.split_n(sep, n)` | at most `n` pieces, the rest in the last |
| `s.rsplit_n(sep, n)` | at most `n` pieces, the rest in the first |
| `s.pad_start(w, fill)`, `s.pad_end(w, fill)` | padded to `w` characters |
| `s.trim_chars(set)` | also `trim_start_chars`, `trim_end_chars` |
| `s.eq_ignore_case(o)` | equal ignoring case, in every script |

`s.lower()` and `s.upper()` follow Unicode's full case mappings in every
script: `"ÉCOLE".lower()` is `"école"`, `"straße".upper()` is
`"STRASSE"`, and a capital sigma at the end of a word lowers to `ς`. The
rules of one language (Turkish dotted i) are `std.unicode.lower_in`.

```mete
fn main() {
	let text := "a=1\nb=2"
	for line in text.lines_iter() {
		if let kv := line.cut("=") {
			print(kv.1)
		}
	}
	print("7".pad_start(3, "0"))    // 007
	print("ÉCOLE".lower())          // école
	print("straße".upper())         // STRASSE
	print("oʻzbek".char_count())    // 6
	print("oʻzbek".is_ascii())      // false
}
```

## Numbers from text {#str.parse}

    s.parse_int() -> ?i64
    s.parse_float() -> ?f64

Both read the whole text as a decimal number and give `none` for
anything else: there is one way to fail, and no error value to look at.
Text from a person or a file is trimmed first.

```mete
fn main() {
	print("42".parse_int())             // 42
	print("-7".parse_int())             // -7
	print(" 42".parse_int())            // none
	print(" 42\n".trim().parse_int())   // 42
	print("4x2".parse_int())            // none
	print("".parse_int())               // none
	print("1.0".parse_int())            // none
	print("9223372036854775808".parse_int())    // none
	print("1.5".parse_float())          // 1.5
	print("2e10".parse_float())         // 20000000000.0
	print("5".parse_float())            // 5.0
	print("1,5".parse_float())          // none

	let port := "80a".parse_int() else 8080
	print(port)                         // 8080
	if let n := "15".parse_int() {
		print(n + 1)                    // 16
	}
}
```

| Text | `parse_int` | `parse_float` |
|---|---|---|
| `42`, `-7`, `+7`, `007` | 42, -7, 7, 7 | 42.0, -7.0, 7.0, 7.0 |
| spaces at an end, `""`, `-` alone | `none` | `none` |
| `1.5`, `.5`, `3.`, `2e10` | `none` | 1.5, 0.5, 3.0, 20000000000.0 |
| `1_000`, `1,000`, `0x1f`, `٣` | `none` | `none` |
| past the type: `9223372036854775808`, `1e999` | `none` | `none`, not infinity |
| `nan`, `inf` | `none` | `none` |
| `1e-999` | `none` | 0.0: too small rounds to zero |

The result is an `i64` or an `f64`. For a smaller type compare first:
`as` keeps the low bits and does not check (`300 as u8` is 44). A number to text is interpolation: `"{n}"`, `"{n:x}"`,
`"{x:.2}"` ([format options](#str.format)).

To say why a text is not a number (which character, where), write the
loop over `s.bytes()` and return an error of your own, as the page on
[errors](#errors) does.

## Edge cases {#str.edges}

| Case | What happens |
|---|---|
| `s[i]` | a byte (`u8`), not a character; `i` out of range is a panic |
| `s[a..b]` in the middle of a character | panic; offsets from `s.find` are always on a boundary |
| `len("oʻzbek")` | 7: bytes; `s.char_count()` is 6 |
| `"a,,b".split(",")`, `"".split(",")` | `["a", "", "b"]`, `[""]`: empty pieces are kept |
| `s.split("")` | panic: an empty separator |
| `s.replace("", x)` | `s` unchanged |
| `s.repeat(0)`, a negative count | `""` |
| `"Z" < "a"` | true: byte order, capitals first |
| `"straße".upper()` | `STRASSE`: the length may change |
| a `{` in a string | starts an interpolation; a literal one is `\{`, or a raw string in backticks |
| `"{x:>8}"`, `"{x:^8}"`, `"{x:#x}"` | errors: the format language has `<` and no other marks; `text.align` centres, `"0x{x:x}"` writes the prefix |
| `a + b` on strings | an error: `"{a}{b}"` |
| `'ab'`, `"a"` where a `char` is expected | errors: a `char` is one character in single quotes |

## Not here {#str.not}

| Looked for | Is |
|---|---|
| `s.len()`, `s.length`, `len(s)` in characters | `len(s)` is bytes; `s.char_count()` is characters |
| `s.chars()`, `s[i]` as a character, `s.charAt(i)` | `for ch in s`; `std.unicode.utf8.chars(s)` for an array |
| `s + t`, `s += t`, `concat`, `strcat` | `"{s}{t}"`; in a loop `fmt.Builder` |
| `format!`, `sprintf`, `f"..."`, `String.format` | interpolation: `"{name}: {n:5}"` |
| `int(s)`, `atoi`, `s.parse::<i64>()`, `parseInt`, `strconv.Atoi` | `s.parse_int()`, an optional |
| `float(s)`, `parseFloat`, `strtod` | `s.parse_float()` |
| `str(n)`, `n.to_string()`, `itoa` | `"{n}"` |
| a number in another base from text | not a method: go over `s.bytes()` |
| `s.strip()`, `s.lstrip()`, `s.rstrip()` | `s.trim()`, `s.trim_start()`, `s.trim_end()` |
| `s.index(sub)`, `s.indexOf(sub)`, `strstr` | `s.find(sub)`: an optional byte offset |
| `sub in s`, `s.includes(sub)` | `s.contains(sub)` |
| `s.startswith`, `s.hasPrefix`, `s.removeprefix` | `s.starts_with(p)`, `s.strip_prefix(p)` (optional), `s.trim_prefix(p)` |
| `s.partition(sep)`, `split_once`, `strings.Cut` | `s.cut(sep)`, `s.rcut(sep)` |
| `s.split()` with no separator | `s.fields()` |
| `sep.join(parts)` | `parts.join(sep)` |
| `s.to_uppercase()`, `toUpperCase`, `s.title()` | `s.upper()`, `s.lower()`; `std.text.title(s)` |
| `s.reverse()`, `s[::-1]` | not a method: `utf8.chars(s)`, reverse the array, `utf8.from_chars` |
| `s.isdigit()`, `c.is_alphabetic()` | `std.unicode.is_digit(c)`, `is_letter(c)` and the rest, on a `char` |
| `s.encode()`, `s.as_bytes()`, `bytes.decode()` | `s.bytes()`; `std.unicode.utf8.from_bytes(bytes)` |
| a string that can be changed: `StringBuilder`, `String::push` | `fmt.Builder`; a `str` never changes |
| a regular expression, `s.match` | [std.regex](#std-regex) |
| wrapping, columns, "did you mean", diff | [std.text](#std-text) |
| a dictionary's order, collation by language | not in std: `<` is byte order |

## bytes {#str.bytes}

    s.bytes() -> []u8

The string's bytes as a view: no copy.

```mete
fn main() {
	print("hé".bytes())         // [104, 195, 169]
}
```

## c_str {#str.c_str}

    s.c_str() -> *u8

The text with a zero byte after it, for C functions. The pointer is valid
for the statement it is written in: pass it, do not keep it.

```mete {.skip}
extern fn strlen(s: *u8) -> usize

fn main() {
	print(strlen("mete".c_str()))   // 4
}
```
