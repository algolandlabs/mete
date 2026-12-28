# std.term {#std-term}

`std.term` is the terminal: colours, the cursor, keys, the mouse. `mete doc
std.term` lists every item. For questions, progress bars, tables and whole
screens take [std.tui](#std-tui), which is built on it.

```mete
const term := @import("std").term

fn main() {
	let red := term.Style.new().fg(term.Color.Red).bold()
	print("{red.paint("error")}: no such file")         // error: no such file
	print(term.display_width("salom 日本"))     // 10
	print(term.strip("\u{1b}[31mx\u{1b}[0m"))   // x
}
```

`paint` puts colour in only when the output is a terminal that shows it:
into a file or a pipe, and with `NO_COLOR` set, the text stays plain.
Writing to the standard error, use
`paint_for(text, term.color_level(2))`.

| You want | Take |
|---|---|
| colours | `Color.Red`, `Color.parse("#ff8800")`, `fg`, `bg` |
| looks | `bold`, `dim`, `italic`, `underlined`, `reverse` |
| the size | `term.terminal_size(1)`: `none` when it is not a terminal |
| a link, the window's title | `term.hyperlink(url, text)`, `term.set_title(s)` |
| the cursor, clearing | `term.move_to(col, row)`, `term.clear(…)`: texts to print |

## Keys {#std-term.keys}

A terminal gives whole lines until it is in raw mode. `Tty` turns that on
and gives events:

```mete {.skip}
const term := @import("std").term

fn main() -> ! {
	let mut tty := try term.Tty.open()
	try tty.enable_raw_mode()
	while true {
		match try tty.read_event() {
			Key(key) => {
				if key.is_char('q') or key.is_ctrl('c') {
					break
				}
				tty.write_str("{key}\r\n")
				try tty.flush()
			}
			_ => {}
		}
	}
	try tty.close()
}
```

In raw mode Ctrl+C is a key like the others and a new line is `\r\n`.
The terminal is put back as it was when the `Tty` goes away, and after a
panic.

## Edge cases {#std-term.edges}

| Case | What happens |
|---|---|
| no terminal (a service, a pipeline) | `Tty.open()` is an error; `terminal_size` is `none` |
| the width of a text | `display_width`, not `len`: escapes take no cells, `日` two |
| Esc and an arrow key | begin with the same byte: a lone Esc is told apart by a short wait |
| tests | `term.TestBackend` is a terminal in memory |
