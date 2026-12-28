# Tutorial: files and the library {#tutorial-files}

The standard library comes with the compiler. A program names what it uses:

```mete
const std := @import("std")
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("spend-")
	defer fs.remove_all(dir) else {}
	let file := "{dir}/spend.txt"

	try fs.append_string(file, "4500;food;bread\n")
	try fs.append_string(file, "2000;bus\n")
	for line in try fs.read_lines(file) {
		print(line)                             // 2000;bus
	}
}
```

- `@import("std")` is the library, and `std.fs` its part for files.
- Reading a file may fail, so `try` stands before it, and `main` is `-> !`.
- `defer` runs its line when the block ends, however it ends. Here it takes the
  folder of the example away.

A file that may not be there yet is no error for us. `else` gives an empty
text:

```mete
const fs := @import("std").fs

fn main() {
	let text := fs.read_string("no-such-file.txt") else ""
	print(len(text.lines()))                    // 0
}
```

## A struct as JSON {#tutorial-files.json}

```mete
const json := @import("std").encoding.json

struct Expense {
	sum: i64
	kind: str
	note: str = ""
}

fn main() -> ! {
	let e := Expense{sum: 4500, kind: "food"}
	let text := json.stringify(e)
	print(text)                                 // {"sum":4500,"kind":"food","note":""}
	let back := try json.decode[Expense](text)
	print(back.kind)                            // food
}
```

Nothing has to be written on the struct for that.

## Finding what there is {#tutorial-files.doc}

```text
$ mete doc std.fs
$ mete doc std.fs.read_lines
```

prints the page of a package, or of one function. The how-to pages begin with
the task: [files](#howto-files), [folders](#howto-folders),
[JSON, TOML, CSV](#howto-data).

## Try it {#tutorial-files.try}

Read a file line by line and print the longest line with its number.

Next: [the whole program](#tutorial-program).
