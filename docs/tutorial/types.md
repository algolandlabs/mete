# Tutorial: your own types {#tutorial-types}

## Values that belong together: struct {#tutorial-types.struct}

What was spent has a sum, a kind and a note:

```mete
struct Expense {
	sum: i64
	kind: str
	note: str = ""
}

fn main() {
	let e := Expense{sum: 4500, kind: "food", note: "bread"}
	let bus := Expense{sum: 2000, kind: "bus"}
	print(e.sum + bus.sum)                      // 6500
	print(e.note)                               // bread
}
```

A field with `=` may be left out. All the others have to be given.

## Functions that belong to it {#tutorial-types.methods}

They stand inside, and take `self`. One that changes the value takes
`mut self`:

```mete
struct Book {
	sums: [..]i64 = []

	fn add(mut self, sum: i64) {
		self.sums.append(sum)
	}

	fn total(self) -> i64 {
		let mut out := 0
		for s in self.sums {
			out += s
		}
		out
	}
}

fn main() {
	let mut book := Book{}
	book.add(4500)
	book.add(2000)
	print(book.total())                         // 6500
}
```

## One of a few: enum {#tutorial-types.enum}

What the user asked for is one of three things, and one of them brings data
with it:

```mete
enum Command {
	Add(sum: i64, kind: str)
	List
	Help
}

fn describe(c: Command) -> str {
	match c {
		Add(sum, kind) => "add {sum} to {kind}"
		List => "show all"
		Help => "help"
	}
}

fn main() {
	print(describe(Command.Add(4500, "food")))  // add 4500 to food
	print(describe(Command.List))               // show all
}
```

`match` has to name each of them. When a fourth command is added later, the
compiler shows every `match` that does not know it yet.

## Try it {#tutorial-types.try}

Give `Expense` a method `fn line(self) -> str` that gives `4500 food (bread)`,
and leaves the brackets out when there is no note.

Next: [when something goes wrong](#tutorial-errors). The rules in full:
[structs](#structs), [enums](#enums).
