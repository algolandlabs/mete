# std.tui {#std-tui}

`std.tui` is programs in the terminal: questions, progress, tables, whole
screens with lists and forms. `mete doc std.tui` lists every item.

## Printing {#std-tui.print}

Every widget can be printed as it is, in the middle of ordinary output:

```mete
const tui := @import("std").tui

fn main() {
	let box := tui.Paragraph.from("salom").with_block(tui.Block.bordered())
	print(tui.render(box, 9).split("\n")[1])    // │salom  │
	tui.print(tui.Table.from_strings(["ism", "yosh"], [["Ali", "20"], ["Vali", "31"]]))
}
```

`tui.print(widget)` takes the terminal's width and its colours;
`tui.render(widget, width)` gives the text.

## Questions {#std-tui.prompt}

```mete {.skip}
const prompt := @import("std").tui.prompt

fn main() -> ! {
	let name := try prompt.input("Ism")
	let langs := ["uz", "en", "ru"]
	let lang := langs[try prompt.select("Til", langs)]
	if try prompt.confirm("Davom etaymi?", true) {
		print("{name}, {lang}")
	}
}
```

`password`, `int`, `float`, `multi_select` and `editor` ask for the rest.
`Prompt.input("Port").with_default("8080").with_validation(check)` is the
long form. When the input is not a terminal the answers are read as lines,
so a script can give them. Ctrl+C and Esc are errors, not answers.

## A whole screen {#std-tui.app}

A program is a struct with `update`, which changes it on an event, and
`view`, which draws it. `tui.run` turns the screen on, calls them, and
puts the terminal back at the end and after a panic.

```mete
const std := @import("std")
const tui := std.tui
const term := std.term

struct Counter {
	n: i64 = 0

	pub fn update(mut self, ctx: tui.Context) -> tui.Flow {
		if ctx.key_char('q') or ctx.key_ctrl('c') {
			return tui.Flow.Quit
		}
		if ctx.key_code(term.KeyCode.Up) {
			self.n += 1
		}
		tui.Flow.Continue
	}

	pub fn view(mut self, f: mut tui.Frame) {
		let parts := tui.Layout.vertical([tui.Constraint.Length(3), tui.Constraint.Fill(1)]).split(f.area())
		f.render(tui.Paragraph.from("n = {self.n}").with_block(tui.Block.bordered().title("Counter")), parts[0])
		f.render(tui.Paragraph.from("up: more, q: quit"), parts[1])
	}
}

fn main() -> ! {
	let mut app := Counter{}
	// `try tui.run(app)` on a real terminal; here one in memory, as in a test.
	let mut screen := term.TestBackend.new(20, 4)
	screen.push_events([
		term.Event.Key(term.KeyEvent.new(term.KeyCode.Up)),
		term.Event.Key(term.KeyEvent.new(term.KeyCode.Char('q'))),
	])
	try tui.run_with(app, screen, tui.Options{})
	print(app.n)                                // 1
}
```

`view` draws everything each time; only the cells that changed are
written. `Flow.Tick(after)` calls `update` again later with
`ctx.is_tick()`: clocks, animations.

| You want | Take |
|---|---|
| to divide the screen | `Layout.vertical([...])`, `horizontal`; `Length(n)`, `Percent(p)`, `Min(n)`, `Fill(weight)` |
| text, frames | `Paragraph`, `Block` |
| choices | `List` with a `ListState`, `Table` with a `TableState`, `Tabs`, `Select`, `RadioGroup`, `Checkbox`, `Button` |
| text to type | `TextInput` with an `InputState`, `TextArea` with an `AreaState` |
| numbers | `Gauge`, `ProgressBar`, `BarChart`, `Sparkline`, `Chart`, `Canvas` |
| clicks | draw with an id, then `ctx.clicked(id)`; `FocusRing` for Tab |

What a widget remembers (what is chosen, how far it is scrolled) is in a
state of your struct; the widget itself is made anew in each `view`.

## Edge cases {#std-tui.edges}

| Case | What happens |
|---|---|
| Ctrl+C in an app | a key: handle it, or the program cannot be left by it |
| `print` while the app runs | spoils the screen: keep a log in the state or in a file |
| long work in `update` | freezes the screen: do it in a task, and wake it with `term.wake()` |
| a window made smaller | `view` is called with the new area; parts with no room are not drawn |
