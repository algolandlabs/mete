# Tutorial: the whole program {#tutorial-program}

Now `spend` itself: it adds to a file, shows what is in it, and sums it up by
kind.

```text
$ mete new spend
$ cd spend
```

makes a folder with `mete.toml`, `main.mete` and `tests/`. Two files of ours
come into it: `book.mete` knows expenses, `main.mete` (in place of the one
there) talks with the user.

## book.mete {#tutorial-program.book}

```mete {.fragment}
const std := @import("std")
const fs := std.fs

pub struct Expense {
	pub sum: i64
	pub kind: str
	pub note: str = ""
}

pub error BadLine {
	NotAnExpense(line: str)
}

/// Reads `4500;food;bread`; the note may be missing.
pub fn parse(line: str) -> BadLine!Expense {
	let parts := line.split(";")
	if len(parts) < 2 {
		return BadLine.NotAnExpense(line)
	}
	let sum := parts[0].parse_int() else return BadLine.NotAnExpense(line)
	Expense{sum: sum, kind: parts[1], note: if len(parts) > 2 { parts[2] } else { "" }}
}

/// All that is in the file; nothing when there is no file yet.
pub fn read(file: str) -> ![..]Expense {
	let mut out: [..]Expense = []
	if not fs.exists(file) {
		return out
	}
	for line in try fs.read_lines(file) {
		out.append(try parse(line))
	}
	out
}

pub fn add(file: str, e: Expense) -> ! {
	try fs.append_string(file, "{e.sum};{e.kind};{e.note}\n")
}

/// The sum of each kind.
pub fn by_kind(all: []Expense) -> map[str]i64 {
	let mut out: map[str]i64 = {}
	for e in all {
		out[e.kind] = out.get(e.kind, default: 0) + e.sum
	}
	out
}

test "a line is read" {
	let e := try parse("4500;food;bread")
	assert(e.sum == 4500 and e.kind == "food" and e.note == "bread")
	assert((try parse("2000;bus")).note == "")
}

test "a bad line is an error" {
	let e := parse("many;food") else return
	panic("it was read: {e.sum}")
}

test "sums by kind" {
	let all := [Expense{sum: 4500, kind: "food"}, Expense{sum: 2000, kind: "bus"}, Expense{sum: 500, kind: "food"}]
	assert(by_kind(all)["food"] == 5000)
}
```

`pub` is what other files may use. The `test` blocks stand beside the code, and
`mete test` runs them; they are not in the program that is built.

## main.mete {#tutorial-program.main}

```mete {.fragment}
const std := @import("std")
const os := std.os
const book := @import("book.mete")

const FILE := "spend.txt"
const HELP := """
	spend add SUM KIND [NOTE]
	spend list
	spend total
	"""

fn main() -> ! {
	let args := os.args()
	let command := if len(args) > 1 { args[1] } else { "help" }
	match command {
		"add" => try add(args[2..])
		"list" => {
			for e in try book.read(FILE) {
				print("{e.sum:10}  {e.kind:<10}{e.note}")
			}
		}
		"total" => {
			let all := try book.read(FILE)
			for kind, sum in book.by_kind(all) {
				print("{kind:<10}{sum:10}")
			}
		}
		_ => print(HELP.trim())
	}
}

fn add(rest: []str) -> ! {
	if len(rest) < 2 {
		print(HELP.trim())
		os.exit(2)
	}
	let sum := rest[0].parse_int() else {
		print("`{rest[0]}` is not a sum")
		os.exit(2)
	}
	let note := rest[2..].join(" ")
	try book.add(FILE, book.Expense{sum: sum, kind: rest[1], note: note})
}
```

`"{e.sum:10}"` writes a number 10 wide, to the right; `"{e.kind:<10}"` a text to
the left.

## Using it {#tutorial-program.run}

```text
$ mete run -- add 4500 food bread
$ mete run -- add 2000 bus
$ mete run -- add 1500 food
$ mete run -- list
      4500  food      bread
      2000  bus
      1500  food
$ mete run -- total
food            6000
bus             2000
```

What stands after `--` goes to the program. `mete build --release` makes the
executable, which you can copy anywhere.

## Testing it {#tutorial-program.test}

`mete test` runs the `test` blocks, and the cases in `tests/cases/`: a case
starts the whole program and compares what it prints. `mete new` left one
there, `hello.txt`, for the program that was in `main.mete` before, so now it
fails. Let us add one of our own, `tests/cases/bad.txt`:

```text
// spend: add many food
A sum that is none.
```

The first line has the arguments; the second is for the reader. What the
program has to print stands in a file beside it, and `--bless` writes that
down from what it prints now:

```text
$ mete test --bless
$ mete test
...
5 passed, 0 failed  in 310.2 ms
```

Read what `--bless` wrote before you keep it: from then on it is what is
right.

More about cases: [case tests](#build-test.cases).

## Going on with it {#tutorial-program.more}

| Next step | Read |
|---|---|
| `--help`, options such as `--month 3` | [the command line](#howto-cli) |
| the date of each expense | [time](#howto-time) |
| a file that is never half written | [files](#howto-files) |
| JSON in the file | [data](#howto-data) |
| the same in the browser | [an HTTP server](#howto-http-server) |

You know enough now to write programs. The language pages that follow say each
rule in full: read the ones you need, in any order. Those after the standard
library, under "Going deeper", are for when a program asks for them:
[several things at once](#concurrency), [C libraries](#c), [conditions that are
proven](#contracts).
