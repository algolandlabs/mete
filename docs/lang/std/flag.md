# std.flag {#std-flag}

`std.flag` reads the command line: options with values, switches,
arguments by position, subcommands. A struct says what the program takes,
one field an option; `--help`, `--version`, the error messages and the
exit status come with it. `mete doc std.flag` lists every item.

```mete {.skip}
const std := @import("std")
const flag := std.flag

struct Args {
	verbose: bool = false
	port: i64 = 8080
	files: [..]str = []
}

fn main() {
	let spec := [
		flag.opt("verbose", short: 'v', help: "more output"),
		flag.opt("port", short: 'p', env: "PORT", help: "listen port"),
		flag.positional("files", help: "inputs"),
	]
	let about := flag.About{name: "tool", version: "1.0", about: "does things", after: ""}
	let args := flag.parse_or_exit(Args{}, spec, std.os.args(), about)
	print("{args.verbose} {args.port} {args.files}")
}
```

```text
$ tool -v --port 9000 a.txt b.txt
true 9000 ["a.txt", "b.txt"]
$ tool --help
tool 1.0 — does things

Usage: tool [OPTIONS] [<FILES>...]

Arguments:
  <FILES>...  inputs

Options:
  -v, --verbose      more output
  -p, --port <PORT>  listen port [default: 8080] [env: PORT]
  -h, --help         print help
  -V, --version      print version
```

`Args{}` is the value of every option that is not given: the fields'
defaults. The first item of `os.args()` is the program itself, and is
passed on as it is.

To run a program with arguments: `mete run tool.mete -- -v a.txt`.

## What a field takes {#std-flag.fields}

The field's name is the option's: `dry_run` is `--dry-run`. Its type says
what is written after it:

| Type | On the command line |
|---|---|
| `bool` | a switch: `--verbose`, and `--no-verbose` to turn it off |
| an integer, a float, `str`, `char` | a value: `--port 9000`, `--port=9000` |
| a plain `enum` | a variant's name: `--mode very-safe` is `Mode.VerySafe` |
| `?T` | a value; `none` when it is not given |
| `[..]T` | may be repeated: `-I a -I b`; as a positional, all the rest |

The table of entries adds what a type cannot say. A field that needs
nothing more can be left out of it.

| Entry | For |
|---|---|
| `flag.opt(name, …)` | any field: `short: 'p'`, `help:`, `env: "PORT"`, `required: true`, `choices: [..]`, `value_name:`, `hidden: true`, `long:` for another name |
| `flag.positional(name, …)` | an argument by its place: `required:`, `multiple:` |
| `flag.counter(name, …)` | an integer that counts: `-vvv` is 3 |
| `flag.command(name, …)` | a subcommand, for the help |

`flag.parse` is the same without the exit: it takes any array of
arguments, which is how a test calls it.

```mete
const flag := @import("std").flag

enum Mode {
	Fast
	VerySafe
}

struct Args {
	mode: Mode = Mode.Fast
	out: ?str = none
	include: [..]str = []
	level: i64 = 0
	dry_run: bool = false
	files: [..]str = []
}

fn read(argv: []str) -> flag.FlagError!Args {
	let spec := [
		flag.opt("include", short: 'I'),
		flag.counter("level", short: 'l'),
		flag.positional("files"),
	]
	flag.parse(Args{}, spec, argv, flag.named("tool"))
}

fn main() -> ! {
	let a := try read(["tool", "--mode", "very-safe", "-I", "x", "-Iy", "-lll", "--dry-run", "a.txt"])
	print(a.mode)                               // Mode.VerySafe
	print(a.include)                            // ["x", "y"]
	print(a.level)                              // 3
	print(a.dry_run)                            // true
	print(a.files)                              // ["a.txt"]
	print(a.out)                                // none
	let b := try read(["tool", "--out=o.txt", "--", "-not-a-flag"])
	print(b.out)                                // o.txt
	print(b.files)                              // ["-not-a-flag"]
}
```

## Subcommands {#std-flag.commands}

`flag.split_command` finds which subcommand a line gives, and what stands
before and after it; each part is then parsed with a struct of its own. Parse
`before` first, with a `flag.command(name)` for each command among the
entries: `tool --help` is answered there and lists them (its command is `""`).
A whole program: [with subcommands](#howto-cli.commands).

The command is the first argument without a dash. `split_command` does not know
which global options take a value: in `tool --file x.txt list` it takes `x.txt`
for the command. Write `--file=x.txt`, or let such an option belong to the
commands, after their name.

```mete
const flag := @import("std").flag

struct Global {
	quiet: bool = false
}

struct Build {
	release: bool = false
	file: str = ""
}

fn run(argv: []str) -> flag.FlagError!str {
	let s := try flag.split_command(argv, ["build", "clean"])
	let global := try flag.parse(Global{}, [flag.opt("quiet", short: 'q')], s.before, flag.named("tool"))
	match s.command {
		"build" => {
			let b := try flag.parse(Build{}, [flag.positional("file", required: true)], s.after, flag.named("tool build"))
			"build {b.file}, release {b.release}, quiet {global.quiet}"
		}
		_ => s.command
	}
}

fn main() {
	print(run(["tool", "-q", "build", "--release", "a.mete"]))    // build a.mete, release true, quiet true
	print(run(["tool", "clean"]))               // clean
	print(run(["tool", "biuld"]))               // FlagError.Unknown(arg: "biuld", suggestion: "build")
	print(run(["tool"]))                        // FlagError.Missing(name: "<COMMAND>")
}
```

In a program an error goes to `flag.exit_with(e, "tool")`, which prints
the help, the version or the error and ends the program as
`parse_or_exit` does. A mistake the program finds itself (a port out of
range) goes the same way with `flag.usage_error("message", "tool")`.

## By name, without a struct {#std-flag.command}

When the options are not known while writing the program, build a
`flag.Command` and read the matches by name.

```mete
const flag := @import("std").flag

fn main() -> ! {
	let cmd := flag.Command.new("tool")
		.arg(flag.opt("name", required: true))
		.arg(flag.opt("count"))
		.default("count", "3")
		.arg(flag.switch("dry", short: 'n'))
		.arg(flag.positional("rest", multiple: true))
	let m := try cmd.parse(["tool", "--name", "ali", "-n", "x", "y"])
	print(m.get("name"))                        // ali
	print(try m.int("count"))                   // 3
	print(m.flag("dry"))                        // true
	print(m.all("rest"))                        // ["x", "y"]
	print(m.present("count"))                   // false
}
```

`m.get(name)` is a `?str`, `m.int(name)` and `m.float(name)` read a
number or fail, `m.count(name)` is a counter's.

`cmd.completions(flag.Shell.Zsh)` is a completion script for the shell;
`flag.completions(name, entries, shell)` the same for the struct form.

## Errors {#std-flag.errors}

`parse_or_exit` writes the message on standard error and exits with 2, as
command-line tools do; `--help` and `--version` print on standard output
and exit with 0.

```text
$ tool --prot 1
error: unexpected argument `--prot` (did you mean `--port`?)

For more information, try 'tool --help'.
```

`flag.parse` gives the same as a `flag.FlagError`; `flag.describe(e)` is
its message.

| Error | When |
|---|---|
| `Unknown(arg, suggestion)` | an option or a subcommand nobody declared; the nearest one, or `""` |
| `MissingValue(option)` | `--port` at the end, without its value |
| `BadValue(option, value, why)` | `--port abc`; a value that does not fit the field's type or its `choices` |
| `Missing(name)` | a `required` entry was not given |
| `Unexpected(arg)` | more plain arguments than were declared |
| `Help(text)`, `Version(text)` | `--help`, `--version` were asked: not mistakes |

```mete
const flag := @import("std").flag

struct Args {
	port: u16 = 80
}

fn check(argv: []str) -> str {
	let a := flag.parse(Args{}, [], argv, flag.named("tool")) else |e| {
		return flag.describe(e)
	}
	"port {a.port}"
}

fn main() {
	print(check(["tool", "--port", "8080"]))    // port 8080
	print(check(["tool", "--port", "abc"]))     // invalid value `abc` for `--port`: not a whole number
	print(check(["tool", "--port"]))            // `--port` needs a value
	print(check(["tool", "--prot", "1"]))       // unexpected argument `--prot` (did you mean `--port`?)
	print(check(["tool", "extra"]))             // unexpected argument `extra`
}
```

## Edge cases {#std-flag.edges}

| Case | What happens |
|---|---|
| `-abc` | `-a -b -c` when they are switches; `-p80` is `-p 80` |
| an option given twice | the last one counts; a `[..]T` field keeps all |
| `--` | everything after it is a plain argument, whatever it begins with |
| an option after the plain arguments | read as one: `tool a.txt -v` |
| `env: "PORT"` | read when the option is not on the line; the line wins, then the environment, then the default |
| a value that begins with `-` | taken as the value: `--port -5`, `--port=-5` |
| an entry whose name is no field of the struct | a panic at the first run: a mistake in the program |
| no arguments at all | the defaults; `required` ones are `Missing` |
| colours in the help | only on a terminal, and not with `NO_COLOR` |

## Not here {#std-flag.not}

| Looked for | Is |
|---|---|
| `argparse`, `click`, `clap` with derive | `flag.parse_or_exit` with a struct |
| Go's `flag.Int("port", …)` | a field `port: i64 = 8080` |
| `sys.argv`, `os.Args`, `process.argv` | `std.os.args()`: the program's name first |
| groups of options that exclude each other | check after parsing, `flag.usage_error(message, name)` |
| a configuration file | `std.encoding.toml` ([TOML](#std-toml)) |
| a question asked in the terminal | `std.tui.prompt` |
| the exit status | `std.os.exit(code)` ([os](#std-os)) |
