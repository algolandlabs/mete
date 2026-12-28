# Read the standard input {#howto-stdin}

A filter, as `sort` or `wc` are: `cat a.txt | mete run count.mete`.

```mete
const io := @import("std").io

fn main() {
	let mut lines := 0
	let mut words := 0
	for line in io.stdin().lines() {
		lines += 1
		words += len(line.fields())
	}
	print("{lines} lines, {words} words")       // 0 lines, 0 words
}
```

`line.fields()` cuts at any white space; `line.split(",")` at a text. A
number: `line.trim().parse_int() else 0`.

| You want | Take |
|---|---|
| all of it as one text | `let mut input := io.stdin()`, `try io.read_to_string(input)` |
| to ask a question | `io.prompt("Ism: ")`, or [std.tui.prompt](#std-tui.prompt) |
| messages that do not mix with the result | `io.eprintln("…")` |

More: [std.io](#std-io).
