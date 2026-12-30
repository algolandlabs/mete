# std.testing {#std-testing}

Most of testing is in the language: `test "name" { }`, `assert`,
`mete test` ([tests](#testing)). `std.testing` has what a test needs beside
them.

| Call | What it does |
|---|---|
| `testing.tmp()` | an empty folder of the test |
| `testing.folder(files)`, `folder_of(dir)` | a new folder with these files, or with a copy of a folder |
| `testing.cmd(program, args)` | a program to run, with its input, environment and time |
| `testing.same(got, want)` | two texts are equal, or the lines that differ are shown |
| `testing.like(got, pattern)` | the same for a text with parts that change |
| `testing.snapshot(got, file)` | the text is the one in a file, which `mete test --bless` writes |

## A folder {#std-testing.tmp}

```mete
const std := @import("std")

fn save(dir: str, text: str) -> std.io.IoError! {
	try std.fs.write_string("{dir}/note.txt", text)
}

test "a note is saved" {
	let dir := std.testing.tmp()
	try save(dir, "hi")
	assert((try std.fs.read_string("{dir}/note.txt")) == "hi")
}

fn main() {
	print(std.fs.is_dir(std.testing.tmp()))     // true
}
```

`testing.tmp()` is an empty folder, the same one for every call in a
test and another for every test, so tests that run at the same time do not
meet. `mete test` removes it when the test passes; when it fails the
folder stays, and the report names it.

`testing.folder` makes a folder in it with files, each a name and its
content; every call makes another one. `folder_of("tests/data/site")` begins with a
copy of a folder instead. The panics of its methods name the file.

```mete
const testing := @import("std").testing

test "a project of two files" {
	let f := testing.folder([("mete.toml", "name = 1"), ("src/main.mete", "")])
	f.write("src/more.mete", "// more")
	assert(f.files() == ["mete.toml", "src/main.mete", "src/more.mete"])
	assert(f.read("mete.toml") == "name = 1" and f.has("src"))
}

fn main() {
	print(testing.folder([("a.txt", "1")]).read("a.txt"))   // 1
}
```

`f.path` is where the folder is, `f.file(name)` the path of a file in it.

## Programs {#std-testing.cmd}

`testing.cmd` runs any program to its end and gives a `Ran`. No shell reads the
arguments.

```mete
const testing := @import("std").testing

test "sort sorts its input" {
	let r := testing.cmd("sort", ["-r"]).stdin("a\nb\n").run().passed()
	assert(r.stdout == "b\na\n" and r.stderr == "")
}

test "a file that is not there" {
	let r := testing.cmd("cat", ["no-such-file"]).run()
	assert(r.code == 1 and r.stderr.contains("no-such-file"))
}

fn main() {
	print(testing.cmd("echo", ["hi"]).run().stdout.trim())  // hi
}
```

| `Cmd` | Default |
|---|---|
| `args(list)` | more arguments |
| `stdin(text)`, `stdin_bytes(data)` | no input |
| `env(name, value)`, `env_remove(name)`, `env_clear()` | the environment of the test |
| `in_dir(dir)` | the folder of the test |
| `within(duration)` | 30 s |

| `Ran` | Is |
|---|---|
| `code` | the exit code, -1 when it was killed |
| `signal` | the signal that ended it, or none |
| `timed_out`, `took` | whether `within` was over; how long it ran |
| `stdout`, `stderr` | what it printed; `stdout_bytes`, `stderr_bytes` as it was |
| `passed()`, `exited(code)` | the same `Ran`, or a panic with all that it printed |
| `describe()` | how it ended and what it printed, for a message of your own |

A failure of `passed`:

```text
FAIL the program is built (build.mete:12)
    panic: `mete build a.mete` ended with 1, not with 0, at build.mete:13:47
    stderr:
        [E0021] Error: `+` is not defined for `str`
```

## Texts {#std-testing.same}

`assert(a == b)` shows both sides whole. For a text of many lines
`testing.same(got, want)` shows the lines that differ, and says it when only
white space does. For an output with a time, a path or a number that is new each
time there is `testing.like(got, pattern)`: in the pattern `<*>` is any
text inside a line, and a line of only `...` any number of lines.

```mete
const testing := @import("std").testing

test "what the build says" {
	let said := "reading 3 files\nwarning: old\nbuilt in 12.5 ms\n"
	testing.like(said, "reading <*> files\n...\nbuilt in <*> ms")
}

fn main() {
	print(testing.difference("a\nX\n", "a\nb\n") else "equal")
	// --- expected
	// +++ got
	// @@ -1,2 +1,2 @@
	//  a
	// -b
	// +X
}
```

`difference` and `unlike` give the reason as a text, or none, where `same` and
`like` panic.

## Snapshots {#std-testing.snapshot}

A long text that a test expects is better kept in a file.
`testing.snapshot(got, file)` compares with it as `same` does. The file is named
from the folder of the project, in which its tests run.

```mete
const testing := @import("std").testing

test "the help" {
	let r := testing.cmd("tally", ["--help"]).run().passed()
	testing.snapshot(r.stdout, "tests/help.txt")
}

fn main() {
	testing.snapshot("", "tests/not-there.txt")     // nothing expected, nothing given
}
```

`mete test --bless` writes the files that differ and shows what changed; read
it, since a wrong text is written too:

```text
bless the help:
    wrote tests/help.txt
    --- expected
    +++ got
    @@ -1,2 +1,3 @@
     Usage: tally [OPTIONS]
    +  --json
       --help
```

A part that is new each time is replaced first:
`testing.snapshot(r.stdout.replace(f.path, "<folder>"), "tests/list.txt")`.

## Edge cases {#std-testing.edges}

| Case | What happens |
|---|---|
| called outside `mete test` | a new temporary folder at each call, which stays: remove it with `fs.remove_all` |
| the folder cannot be made | a panic |
| a name in a folder that leads out of it (`../a`, `/a`) | a panic |
| a program that cannot be started | a panic; one that fails is for the test to judge |
| a program that is over its time | it is killed; what it had printed is in `Ran` |
| a program that prints more than 64 MB | it is killed, and `passed` says so |
| a program that leaves another one running | that one is not waited for; `mete test` ends it with the test |
| a snapshot's file is not there | the same as an empty one; an empty text leaves no file |
| only a snapshot's file was changed | `mete test --changed` does not run its test: it looks at the code |
| the line breaks at the end | compared by `same`, not by `like` |
| a test that changes the working folder, an environment variable | seen by the other tests in the same program: pass paths instead |

## Not here {#std-testing.not}

| Looked for | Is |
|---|---|
| `assertEqual(a, b)`, `assert_eq!`, `expect(x).toBe(y)` | `assert(a == b)`: a failure shows both sides |
| comparing floats | `std.math.approx(a, b)` ([math](#std-math.approx)) |
| a test that expects a panic | `test "name" panics "part" { }` ([panics](#testing.panics)) |
| a test that expects an error | `assert(f() == MyError.Bad)` ([errors](#testing.errors)) |
| `setUp`, `tearDown`, fixtures | a function that makes the value, `defer` for what ends it |
| parametrized tests | an array of cases and a loop |
| mocks | pass an interface or a function: `io.Reader`, `fn() -> time.Time` |
| what a program logs | `log.Captured` ([log](#std-log.logger)) |
| a benchmark | `bench "name" { }` ([benchmarks](#testing.bench)) |
