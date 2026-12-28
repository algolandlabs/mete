# std.os {#std-os}

`std.os` is what is around the program: its arguments, the environment, the
user's folders, this process, other programs and signals. `mete doc std.os`
lists every item.

```mete
const os := @import("std").os

fn main() -> ! {
	try os.set_env("DOCS_OS", "yes")
	print(os.env("DOCS_OS") else "no")            // yes
	print(os.expand("[$DOCS_OS]"))                // [yes]
	print(os.env("DOCS_OS_NOT_SET") == none)      // true
	let out := try os.Command.new("echo").arg("hi").output()
	print(out.stdout_text().trim())               // hi
}
```

## Arguments and the end {#std-os.args}

`os.args()` is a `[..]str`, the program's name first, so the user's begin
at 1: `os.args()[1..]`. For options, defaults and `--help` take
[std.flag](#std-flag).

A program that comes to the end of `main` ends with 0. An error returned
from `fn main() -> !` is printed to the standard error and ends it with 1,
and a panic with 101. `os.exit(3)` ends it at once with a code of
yours: `defer`s and drops do not run.

## The environment {#std-os.env}

| Call | Gives |
|---|---|
| `os.env("HOME")` | `?str`: `none` when it is not set; an empty value is a value |
| `os.env_or("PORT", "8080")` | the value or the default |
| `os.set_env(k, v)`, `os.unset_env(k)` | for this program and what it starts later |
| `os.vars()` | all of them: `name`, `value` |
| `os.expand("$HOME/x")` | the text with `$NAME` and `${NAME}` put in |

## Running a program {#std-os.command}

`os.Command` takes a program and its arguments, each one as it is. There
is no shell in between: `*`, `$HOME`, `|` and spaces mean nothing, and a
name from outside cannot become a command.

| Call | Does |
|---|---|
| `command.run()` | runs it on this terminal; a code other than 0 is an error |
| `command.status()` | the same, and gives how it ended |
| `command.output()` | collects `stdout` and `stderr` |
| `command.spawn()` | starts it and goes on |
| `command.replace()` | this program becomes that one: the same process, no way back |

```mete
const os := @import("std").os

fn main() -> ! {
	let out := try os.Command.new("sh").with_args(["-c", "echo ok; echo bad >&2; exit 3"]).output()
	print(out.stdout_text().trim())             // ok
	print(out.stderr_text().trim())             // bad
	print(out.status.code())                    // 3
	print(out.status.success())                 // false
	let env := try os.Command.new("sh").with_args(["-c", "echo $NAME; pwd"]).env("NAME", "Ali").current_dir("/").output()
	print(env.stdout_text().split("\n")[..2])    // ["Ali", "/"]
}
```

A code other than 0 is no error of `output()`: look at `out.status`. What
the shell does (`|`, `>`, `*`) is done here: `fs.glob` for names,
`stdout(os.Stdio.Fd(file.raw_fd()))` to write into a file, or
`sh -c` when the text is yours alone.

### Talking to it {#std-os.command.pipes}

`Stdio.Piped` makes a pipe, `Stdio.Null` nothing, `Stdio.Inherit` this
program's own stream. Close the child's input when all is written: many
programs wait for its end.

```mete
const std := @import("std")
const os := std.os

fn main() -> ! {
	let mut child := try os.Command.new("sort").stdin(os.Stdio.Piped).stdout(os.Stdio.Piped).spawn()
	if let input := std.mem.take(child.stdin) {
		let mut pipe := input
		try std.io.write_str(pipe, "b\na\n")
		try pipe.close()
	}
	let out := try child.wait_with_output()
	print(out.stdout_text().split("\n")[..2])    // ["a", "b"]
}
```

`child.wait()` waits, `child.try_wait()` looks, `child.kill()` ends it.
What the child started goes on without it; to end all of them, start it
with `command.group()` and call `child.kill_group()`.
`command.terminal(cols, rows)` runs it on a terminal of its own, for
programs that behave otherwise without one.

## Signals {#std-os.signals}

`os.notify` turns signals into values; the program then ends when it is
ready.

```mete
const os := @import("std").os

fn main() -> ! {
	let signals := try os.notify([os.Signal.Int, os.Signal.Term])
	try os.raise(os.Signal.Term)                // as `kill` from outside
	for signal in signals {
		print("got {signal}, closing")          // got Term, closing
		break
	}
}
```

## This process {#std-os.process}

`os.pid()`, `os.executable()`, `os.hostname()`, `os.user_name()`,
`os.cpu_count()`; `os.name()` is `linux`, `macos` or `windows`, and
`os.arch()` `x86_64` or `arm64`, both of the machine the program runs on.
What differs by system at compile time is a file of its own
([modules](#modules)). `os.which("git")` finds a program in `PATH`.

## The user's folders {#std-os.folders}

| Function | Linux | macOS | Windows |
|---|---|---|---|
| `home_dir()` | `$HOME` | `$HOME` | `%USERPROFILE%` |
| `config_dir()` | `$XDG_CONFIG_HOME`, `~/.config` | `~/Library/Application Support` | `%APPDATA%` |
| `data_dir()` | `$XDG_DATA_HOME`, `~/.local/share` | `~/Library/Application Support` | `%APPDATA%` |
| `cache_dir()` | `$XDG_CACHE_HOME`, `~/.cache` | `~/Library/Caches` | `%LOCALAPPDATA%` |
| `state_dir()` | `$XDG_STATE_HOME`, `~/.local/state` | `~/Library/Application Support` | `%LOCALAPPDATA%` |
| `temp_dir()` | `$TMPDIR`, `/tmp` | `$TMPDIR`, `/tmp` | `%TMP%`, `%TEMP%` |

## Errors {#std-os.errors}

Calls that fail give an `io.IoError` ([its kinds](#std-io)).

| Error | When |
|---|---|
| `NotFound` | no such program in `PATH`, or no such `current_dir` |
| `PermissionDenied` | the file may not be run |
| `InvalidData(what)` | `command.run()` of a program that ended with another code than 0: `false: exit status: 1` |
| `BrokenPipe` | the child has closed its input |

## Edge cases {#std-os.edges}

| Case | What happens |
|---|---|
| a child ended by a signal | `status.code()` is `none`, `status.signal()` the signal |
| `output()` of a program that writes much | read while it runs: it does not get stuck |
| `wait()` with a pipe nobody reads | the child waits for ever: use `wait_with_output` |
| `current_dir("x")` and a program `./a` | `./a` is looked for in `x` |
| output that is not UTF-8 | `stdout_text()` puts `U+FFFD`; `out.stdout` has the bytes |
| a child that is dropped, not waited for | it runs on |

## On Windows {#std-os.windows}

- The name of a variable is the same in any case of letters: `PATH`, `Path`.
- `PATH_LIST_SEP` is `;`.
- `args()` cuts the system's one line by the rules C programs follow there.
- `user_name()` is `%USERNAME%`.

### Other programs {#std-os.windows.programs}

- A program is given one line of text; `Command` writes it so that programs
  that follow the rules of C get the arguments unchanged.
- A name is looked up in the folders of `PATH`, not in the current one, with
  `.com`, `.exe`, `.bat` and `.cmd` tried after it. A name with a `\`, a `/`
  or a `:` is a path.
- A `.bat` or `.cmd` is run by the system's `cmd.exe`. Its arguments are
  quoted so that none can become a command; one with a line break in it is
  `InvalidInput`.
- The child gets its three streams and no other handle of the program.
- After `env_clear` the child has not even `SystemRoot`, which some programs
  of the system need: set it.
- `ExitStatus` is `Signaled` for a child that Ctrl+C ended (`Int`) and for
  one that this program ended with `kill` (`Kill`); any other end is a code.
- `Command.terminal` needs Windows 10 1809 or newer: an error before that.
  What is read is the console's picture of what the child wrote, not its
  bytes: the same screen, often in other escapes. `foreground` is an error.

### Signals {#std-os.windows.signals}

| Signal | When |
|---|---|
| `Int` | Ctrl+C |
| `Quit` | Ctrl+Break |
| `Hup` | the console's window is closed |
| `Term` | the user logs off, the system shuts down |

The others can be subscribed to and never come. After `Hup` and `Term` the
system gives the program some seconds, then ends it: `ignore` does not stop
that. Another process can only be ended, with `Kill`; `kill` with any other
signal is an error. `raise` works for the four above.

## Not here {#std-os.not}

| Looked for | Is |
|---|---|
| `subprocess.run("a b c", shell=True)`, `system("…")` | `Command.new("sh").with_args(["-c", text])`, for a text of yours only |
| `sys.argv`, `process.argv` | `os.args()` |
| `os.path.join`, `os.listdir`, `os.remove` | `std.path`, `std.fs` |
| `sys.stdin`, `sys.stdout` | [std.io](#std-io) |
| `atexit` | `defer` in `main` |
| `os.system` colours, the size of the terminal | `std.term` |
