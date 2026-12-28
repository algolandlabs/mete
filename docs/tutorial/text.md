# Tutorial: text {#tutorial-text}

A `str` is text, and does not change: what works on it gives a new one.

```mete
fn main() {
	let line := "  Bread, 4500  "
	let clean := line.trim()
	print(clean.lower())                        // bread, 4500
	print(clean.contains("Bread"))              // true
	print(clean.replace(", ", ": "))            // Bread: 4500
}
```

Texts are joined with braces, there is no `+` for them:

```mete
fn main() {
	let first := "Ali"
	let last := "Valiyev"
	print("{first} {last}")                     // Ali Valiyev
}
```

## Taking it apart {#tutorial-text.split}

```mete
fn main() {
	let line := "food;4500;bread"
	for part in line.split(";") {
		print(part)                             // bread
	}
}
```

A number in a text is still text. `parse_int` reads it, and may find none; what
stands after `else` is taken then:

```mete
fn main() {
	let sum := "4500".parse_int() else 0
	print(sum + 500)                            // 5000
	let bad := "many".parse_int() else 0
	print(bad)                                  // 0
}
```

[A later page](#tutorial-errors) tells more about things that may fail.

## Letters and bytes {#tutorial-text.bytes}

`len` counts bytes, and a letter may have more than one. `for` walks over
characters:

```mete
fn main() {
	let word := "чой"
	print(len(word))                            // 6
	print(word.char_count())                    // 3
	for ch in word {
		print(ch)                               // й
	}
}
```

## Several lines {#tutorial-text.lines}

```mete
fn main() {
	let help := """
		spend add SUM KIND
		spend list
		"""
	print(len(help.trim().lines()))             // 2
}
```

The indentation in front of all the lines is left out.

## Try it {#tutorial-text.try}

Read `"2026-03-08"` into three numbers and print them as `8.3.2026`.

Next: [lists and maps](#tutorial-lists). All that a `str` can do:
[str](#str), or `mete doc str`.
