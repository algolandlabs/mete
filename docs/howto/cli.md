# Read the command line {#howto-cli}

Describe the arguments as a struct with its defaults, and say what each
one is; `--help`, the checks and the messages come from that.

```mete
const std := @import("std")
const flag := std.flag

struct Args {
	files: [..]str = []
	lines: i64 = 10
	verbose: bool = false
}

fn main() {
	let spec := [
		flag.positional("files", help: "what to read"),
		flag.opt("lines", short: 'n', help: "how many lines"),
		flag.opt("verbose", short: 'v', help: "more output"),
	]
	let about := flag.About{name: "first", version: "1.0", about: "the first lines of files", after: ""}
	// In a program: `std.os.args()` for the list.
	let argv := ["first", "-n", "3", "a.txt", "b.txt"]
	let args := flag.parse_or_exit(Args{}, spec, argv, about)
	print("{args.files} {args.lines} {args.verbose}")    // ["a.txt", "b.txt"] 3 false
}
```

## With subcommands {#howto-cli.commands}

`tool add TEXT`, `tool list`: `split_command` finds the command, and each has
a struct of its own.

```mete
const std := @import("std")
const flag := std.flag

struct Global {
	quiet: bool = false
}

struct Add {
	text: str = ""
}

struct List {
	all: bool = false
}

fn run(argv: []str) -> flag.FlagError! {
	let about := flag.About{name: "todo", version: "1.0", about: "a list of things to do", after: ""}
	let commands := [
		flag.command("add", help: "adds one"),
		flag.command("list", help: "shows them"),
		flag.switch("quiet", short: 'q', help: "says less"),
	]
	let s := try flag.split_command(argv, ["add", "list"])
	// What stands before the command; `todo --help` ends here.
	let _global := try flag.parse(Global{}, commands, s.before, about)
	match s.command {
		"add" => {
			let a := try flag.parse(Add{}, [flag.positional("text", required: true)], s.after, flag.named("todo add"))
			print("added {a.text}")
		}
		_ => {
			let a := try flag.parse(List{}, [flag.switch("all", help: "the done ones too")], s.after, flag.named("todo list"))
			print("all: {a.all}")
		}
	}
}

fn main() {
	// In a program: `run(std.os.args())`.
	run(["todo", "add", "milk"]) else |e| flag.exit_with(e, "todo")       // added milk
	run(["todo", "list", "--all"]) else |e| flag.exit_with(e, "todo")     // all: true
	match run(["todo", "--help"]) {
		Help(text) => print(text.contains("adds one"))      // true
		_ => {}
	}
}
```

A mistake inside a command is best shown with its own name, so that the hint
says `try 'todo add --help'`: `flag.exit_with(e, "todo add")`.

Without a library, `os.args()` is a list, the program's name first. The
code a program ends with: 0 at the end of `main`, 1 for an error `main`
returns, `os.exit(2)` for one of yours. A function of your own that ends with
`os.exit` is `-> never`, and may stand where a value is asked:
`let text := fs.read_string(p) else |e| fail("{p}: {e}")`.

More: [std.flag](#std-flag), [std.os](#std-os).
