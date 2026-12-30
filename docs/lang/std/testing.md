# std.testing {#std-testing}

Most of testing is in the language: `test "name" { }`, `assert`,
`mete test` ([tests](#testing)). `std.testing` has what a test needs beside
them.

| Call | What it does |
|---|---|
| `testing.tmp()` | an empty folder of the test |
| `testing.folder(files)`, `folder_of(dir)` | a new folder with these files, or with a copy of a folder |
| `testing.cmd(program, args)` | a program to run, with its input, environment and time |
| `testing.cmd(program, args).start()` | the same program beside the test: a server |
| `testing.proxy(target)` | a network to a server that is slow or breaks when told to |
| `testing.eventually(is_so)` | waits until something is so |
| `testing.virtual_time(f)` | hours of waiting in no time |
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

`run` runs any program to its end and gives a `Ran`. No shell reads the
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

## Services {#std-testing.service}

`start` in place of `run` lets the program run beside the test and gives a
`Service`. It ends with its value, also when the test panics.

```mete
const testing := @import("std").testing

test "a server says when it is ready" {
	let mut s := testing.cmd("sh", ["-c", "echo ready at 8080; exec sleep 60"]).start()
	assert(s.wait_for("ready at") == "ready at 8080")
	assert(s.is_running())
	let r := s.stop()
	assert(r.stdout == "ready at 8080\n")
}

fn main() {
	let mut s := testing.cmd("echo", ["done"]).start()
	print(s.wait().passed().stdout.trim())      // done
}
```

| `Service` | What it does |
|---|---|
| `wait_for(part)` | waits for a line with `part`, in either output, and gives it; the next call looks after it |
| `wait_port(port)` | waits until something listens at the port |
| `stdout()`, `stderr()`, `is_running()`, `id` | how it stands now |
| `signal(sig)` | sends a signal |
| `stop()` | asks it to end, kills it after 5 s, and gives the `Ran` |
| `wait()` | waits until it ends by itself |

Each wait lasts as long as `within` says, 30 s without it, and is then a panic
with all that the program printed; so is a program that ends while it is waited
for.

A server that takes the port 0 and prints the one it got is asked with
`wait_for`. For another there is `testing.free_port()`, a port at which nothing
listens: in the moment before the server takes it, another program may.

## A bad network {#std-testing.proxy}

`testing.proxy("127.0.0.1:5432")` listens at a port of its own and passes each
connection on. The program under test connects to `p.addr()`, and the test tells
the proxy what goes wrong.

```mete
const std := @import("std")
const testing := std.testing

// A server that greets, and its address.
fn server() -> str {
	let l := std.net.listen("127.0.0.1:0") else |e| panic("{e}")
	let addr := "127.0.0.1:{l.port()}"
	std.task.spawn(fn() {
		for c in l {
			let _ := c.write("hello".bytes()) else 0
			c.close()
		}
	})
	addr
}

fn heard(addr: str) -> i64 {
	let c := std.net.connect(addr) else return -1
	let mut buf: [100]u8
	let n := c.read(buf) else 0
	c.close()
	n
}

test "an answer that breaks off" {
	let p := testing.proxy(server())
	p.cut_after(2)
	assert(heard(p.addr()) == 2)
	assert(heard(p.addr()) == 5)
}

fn main() {
	let p := testing.proxy(server())
	print(heard(p.addr()))                      // 5
	p.down()
	print(heard(p.addr()))                      // 0
}
```

| `Proxy` | The network |
|---|---|
| `delay(duration)` | everything arrives later, in both directions |
| `rate(bytes)` | no more than so many bytes a second, in each direction |
| `hold()`, `resume()` | nothing arrives and nothing ends, until it goes on |
| `cut()` | every connection ends now; what was on its way is lost |
| `cut_after(bytes)` | the server's answer ends after so many bytes, once |
| `down()`, `up()` | the server is gone, and back |
| `connections()` | how many pass through it |
| `close()` | the end of the proxy |

A fault lasts until it is taken back: `delay` with zero, `rate(0)`. While the
server is `down` a new connection is made and ends at once; a port that refuses
is that of `free_port()`. The proxy passes TCP, TLS inside it too, and no UDP.

## Waiting {#std-testing.eventually}

What another task or program does takes its own time. `testing.eventually` asks
again and again until the answer is `true`, and goes on at once; after 5 s, or
`within`, it is a panic.

```mete
const std := @import("std")
const task := std.task
const testing := std.testing

fn main() {
	let done := task.Atomic[i64].new(0)
	task.spawn(fn() { done.store(1) })
	testing.eventually(fn() -> bool { done.load() == 1 })
	testing.eventually(fn() -> bool { true }, within: std.time.Duration.secs(1))
	print("done")                               // done
}
```

A `sleep` in its place makes the test slow on most days and fail on some.

## Virtual time {#std-testing.virtual}

Timeouts, retries, caches and tickers wait for minutes and hours.
`testing.virtual_time` runs a function with a clock that stands still while
anything runs, and that jumps to the next moment somebody waits for when every task
waits. Nothing is really waited for, and the times are exact.

```mete
const std := @import("std")
const testing := std.testing
const time := std.time

fn fetch(tries: i64) -> i64 {
	for i in 0..tries {
		time.sleep(time.Duration.mins(i + 1))       // a longer pause each time
	}
	tries
}

fn main() {
	testing.virtual_time(fn() {
		let began := time.Instant.now()
		assert(fetch(4) == 4)
		assert(began.elapsed().as_mins() == 1 + 2 + 3 + 4)
	})
	print("ten minutes passed")                    // ten minutes passed
}
```

Both clocks follow it, `time.Instant.now()` and `time.Time.now()`, and so do
`sleep`, timers, tickers, and the time limits of channels and `task.select`. After it
they go on from where they are, and never go back.

It ends with a panic when it cannot go on:

| What happens | The panic |
|---|---|
| every task waits, and none for a time | `every task waits, and nothing will wake one` |
| more than a day would pass: a loop that sleeps without end | `virtual time went past 1d` |

A test that needs longer says so: `within: time.Duration.days(31)`.

What takes real time has its limits here:

- A socket panics: nobody can tell whether something is on its way through the
  system. An `http.App` is called without one by `http.testing.Client`.
- The clock stands while a program of `testing.cmd` or `std.os` runs, and while a
  `task.thread` works. Such a thread cannot sleep; it may wait for a task.
- In it, and from then on in the same test, tasks are the light ones of the
  `server` profile, also in `app`.
- There is none on WebAssembly.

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
| a program that prints more than 16 MB | it is killed, and `passed` says so |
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
| a fake clock, `synctest`, `useFakeTimers` | `testing.virtual_time` ([virtual time](#std-testing.virtual)) |
| `sleep` until something has happened | `testing.eventually` ([waiting](#std-testing.eventually)) |
| HTTP and WebSocket in a test | the clients of [std.http](#std-http.client), or `http.testing.Client` with no socket |
| a benchmark | `bench "name" { }` ([benchmarks](#testing.bench)) |
