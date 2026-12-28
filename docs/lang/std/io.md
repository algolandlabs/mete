# std.io {#std-io}

`std.io` is bytes that come and go: the standard input, output and error,
readers and writers over anything (a file, a socket, memory), buffering,
and reading by lines and words. What goes wrong is an `io.IoError`.
Files are opened by [`std.fs`](#std-fs); `print` and `"{x}"` are the
language's own ([print](#fn.print)). `mete doc std.io` lists every
item.

```mete
const io := @import("std").io

fn main() -> ! {
	let input := io.Buffer.from_str("3 apples\n12 pears\n")
	let mut total := 0
	for line in io.lines(input) {
		let count := line.split(" ")[0].parse_int() else 0
		total += count
	}
	print(total)                                // 15
}
```

A program that reads its standard input has `io.stdin()` where this one has
the buffer.

## Readers and writers {#std-io.traits}

Four interfaces, and a type is one by having the function (no declaration):

| Interface | Has | Is |
|---|---|---|
| `io.Reader` | `read(buf) -> IoError!i64` | a source of bytes |
| `io.Writer` | `write(data) -> IoError!i64`, `flush()` | a sink of bytes |
| `io.BufRead` | `fill_buf()`, `consume(n)` | a reader one can look ahead in: lines and words need it |
| `io.Seeker` | `seek(pos) -> IoError!i64` | a position that moves |
| `io.Closer` | `close() -> IoError!` | a resource given back, with the error its release met |

`read` may give fewer bytes than the buffer holds, and 0 means the input
has ended. `write` may take fewer bytes than it was given. A program
rarely calls either: the functions below go on until all is done.

| Type | Reader | BufRead | Writer | Seeker |
|---|---|---|---|---|
| `io.Stdin` | yes | yes | | |
| `io.Stdout`, `io.Stderr` | | | yes | |
| `io.Buffer` (memory, a queue) | yes | yes | yes | |
| `io.BytesReader` (memory, a copy) | yes | yes | | yes |
| `io.buffered.BufReader[R]` | yes | yes | | |
| `io.buffered.BufWriter[W]` | | | yes | |
| `fs.File` | yes | | yes | yes |

A function that takes any of them is generic, and takes it `mut`:

```mete
const io := @import("std").io

fn shout[W: io.Writer](out: mut W, s: str) -> io.IoError! {
	try io.write_line(out, s.upper())
}

fn main() -> ! {
	let mut b := io.Buffer.new()
	try shout(b, "hello")
	print(b.text() == "HELLO\n")                // true
	let mut out := io.stdout()
	try shout(out, "to the terminal")           // TO THE TERMINAL
}
```

## Writing {#std-io.write}

| Function | Writes |
|---|---|
| `io.write_str(w, s)` | the text `s` |
| `io.write_line(w, s)` | `s` and a line break |
| `io.write_all(w, bytes)` | all of the bytes, going on after a short write |
| `io.eprintln(s)` | `s` and a line break to the standard error |

`print` writes a line to the standard output; `io.stdout()` is the same
stream, so the two come out in the order they were written.

```mete
const io := @import("std").io

fn main() -> ! {
	let mut out := io.stdout()
	try io.write_str(out, "no line break, ")
	try io.write_line(out, "then one")          // no line break, then one
	print("after")                              // after
	io.eprintln("this goes to the standard error")
}
```

The standard output is buffered: by lines on a terminal, in blocks when
it goes to a file or a pipe. `out.flush()` sends what is held. Reading the
standard input flushes it first, so a question is seen before its answer is
waited for; `io.prompt("Name: ")` writes, flushes and reads the line. The
standard error is not buffered.

## Reading everything {#std-io.read-all}

| Function | Gives |
|---|---|
| `io.read_all(r)` | every byte to the end, `[..]u8` |
| `io.read_to_string(r)` | the same as text; `InvalidData` when it is not UTF-8 |
| `io.read_exact(r, buf)` | fills `buf`; `UnexpectedEof` when the input ends first |
| `io.copy(r, w)` | moves everything from `r` to `w`; how many bytes |
| `io.copy_n(r, w, n)` | at most `n` bytes; how many (fewer when the input ended) |

```mete
const io := @import("std").io

fn main() -> ! {
	let mut r := io.BytesReader.from_str("abcdef")
	let mut head: [2]u8 = [0, 0]
	try io.read_exact(r, head[..])
	print(head)                                 // [97, 98]
	print(try io.read_to_string(r))             // cdef
	print(try io.read_to_string(r) == "")       // true
}
```

The whole standard input as one string is
`try io.read_to_string(io.stdin())`.

## Lines {#std-io.lines}

`io.lines(r)` gives the lines of a `BufRead` to a `for`; `io.stdin().lines()`
is the standard input's. A line comes without its line break: `\n`, or
`\r\n` (a Windows file reads the same). `io.read_line(r)` reads one.

```mete
const io := @import("std").io

fn main() -> ! {
	let mut r := io.Buffer.from_str("one\r\ntwo\n\nlast")
	print(try io.read_line(r))                  // one
	for line in io.lines(r) {
		print("[{line}]")
	}
	// [two]
	// []
	// [last]
}
```

`io.lines` takes the reader (`own`): to go on reading it after the loop,
read line by line with `io.read_line` instead.

A loop over lines ends at the end of the input and also at a failure. To
tell them apart, keep the iterator and ask it:

```mete
const io := @import("std").io

fn main() {
	let bad: [..]u8 = [111, 107, 10, 255, 254, 10, 110, 101, 120, 116, 10]
	let mut lines := io.lines(io.BytesReader.new(bad[..]))
	while true {
		let line := lines.next() else break
		print(line)                             // ok
	}
	if let why := lines.cause() {
		print(io.describe(why))                 // invalid data: the line is not UTF-8
	}
}
```

## Words and other pieces {#std-io.scan}

A scanner cuts the input into tokens: `scan()` moves to the next and says
whether there was one, `text()` is it.

| Made by | Tokens |
|---|---|
| `io.scanner(r)` | lines |
| `io.word_scanner(r)` | words: what spaces, tabs and line breaks separate |
| `io.scanner_with(r, split)` | as an `io.Split` says: `Lines`, `Words`, `Bytes` (one byte each) |

```mete
const io := @import("std").io

fn main() {
	let mut s := io.word_scanner(io.Buffer.from_str("  12  7\n\t30 "))
	let mut sum := 0
	while s.scan() {
		sum += s.text().parse_int() else 0
	}
	print(sum)                                  // 49
	print(s.cause() == none)                    // true
}
```

`s.max_token` is the longest token taken (a line of a gigabyte is not read
into memory): a longer one ends the scan with `TooLong`.

`io.read_until(r, byte)` reads up to and including a byte of your choice,
`io.read_byte(r)` one byte, `io.peek_byte(r)` the next byte without taking
it.

## In memory {#std-io.memory}

`io.Buffer` is a queue of bytes: what is written goes to its end, what is
read comes from its front. It is how text is built by functions that write
to any `Writer`, and how a function that reads any `Reader` is tested.
`io.BytesReader` reads a copy of some bytes and can seek in them.

```mete
const io := @import("std").io

fn main() -> ! {
	let mut b := io.Buffer.new()
	try io.write_str(b, "key=")
	try io.write_line(b, "value")
	print(b.len())                              // 10
	print(try io.read_until(b, 61))             // [107, 101, 121, 61]
	print(b.text() == "value\n")                // true
	b.reset()
	print(b.len())                              // 0
}
```

To put text together from pieces, `fmt.Builder` ([std.fmt](#std-fmt)) is
the lighter tool; a `Buffer` is for code written against `Writer`.

## Buffering {#std-io.buffered}

Each `read` or `write` of a file or a socket is a call to the system. A
buffer in between makes many small ones few:

- `io.buf_reader(file)` reads in blocks of 8 KiB and is a `BufRead`: lines
  and words can be read from it. A `fs.File` alone is not one.
- `io.buf_writer(file)` holds small writes back and passes them on in
  blocks. **What it still holds is written when it is closed**: end with
  `try w.close()`, which also reports the error of that last write. A
  writer that is only dropped writes what it holds too, but cannot say
  that it failed (a `--dev` build prints a warning then).

```mete
const std := @import("std")
const io := std.io
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-io-")
	defer fs.remove_all(dir) else {}
	let path := "{dir}/numbers.txt"

	let mut w := io.buf_writer(try fs.create(path))
	for n in 1..4 {
		try io.write_line(w, "{n * n}")
	}
	try w.close()

	let mut sum := 0
	for line in io.lines(io.buf_reader(try fs.open(path))) {
		sum += line.parse_int() else 0
	}
	print(sum)                                  // 14
}
```

The file goes with its reader or writer: it is closed when that ends.

## Adapters {#std-io.adapters}

| Made by | Is |
|---|---|
| `io.limited(r, n)` | a reader of at most `n` bytes of `r`, then the end |
| `io.tee(r, w)` | a reader of `r` that writes all it reads to `w` too |
| `io.counting(w)` | a writer to `w` whose `count` is the bytes written |
| `io.Discard{}` | a writer that keeps nothing |
| `io.Empty{}` | a reader with nothing in it |

```mete
const io := @import("std").io

fn main() -> ! {
	let mut first := io.limited(io.Buffer.from_str("abcdefgh"), 3)
	print(try io.read_to_string(first))         // abc

	let mut counted := io.counting(io.Discard{})
	try io.write_str(counted, "twelve bytes")
	print(counted.count)                        // 12
}
```

## Edge cases {#std-io.edges}

| When | What happens |
|---|---|
| the input is empty | `io.lines` gives no line; `read_all` an empty array; `read_to_string` `""`; `read_line`, `read_byte`, `read_until` fail with `Eof` |
| the last line has no line break | it is a line like the others |
| the input ends with a line break | there is no empty line after it |
| an empty line in the middle | the line `""` |
| a line ends in `\r\n` | both are taken off; a `\r` elsewhere stays |
| a line is not UTF-8 | `read_line` fails with `InvalidData`; a loop over `io.lines` ends there (`cause()`); read bytes with `read_until(r, 10)` instead |
| `read_until` finds no delimiter | it gives what was left, without one |
| `read_exact` gets too few bytes | `UnexpectedEof`; the bytes that came are in the buffer |
| `copy_n` asks for more than there is | no error: it says how many it moved |
| the reader of the standard output has gone (`prog \| head`) | the system ends the program quietly at its next write, as it does other tools; a pipe to a program you started (`std.os`) or a socket fails with `BrokenPipe` instead |
| the standard output is a file | nothing is written until the buffer is full or the program ends: `flush` to be seen now |

```mete
const io := @import("std").io

fn main() {
	let mut empty := io.Buffer.new()
	let line := io.read_line(empty) else |e| "nothing: {io.describe(e)}"
	print(line)                                 // nothing: end of input

	let mut n := 0
	for _ in io.lines(io.Buffer.from_str("a\nb\n")) {
		n += 1
	}
	print(n)                                    // 2
}
```

## Errors {#std-io.errors}

`io.IoError` is the error of every function here and of `std.fs`, `std.net`
and the others that touch the system. `io.describe(e)` is its words, with
the system's own for those it caused (`not found: No such file or
directory`).

| Variant | When | Usually |
|---|---|---|
| `NotFound`, `PermissionDenied`, `AlreadyExists`, `IsDirectory`, `NotDirectory`, `NoSpace` | the system refused a file | say which path and stop |
| `BrokenPipe` | the other end of a pipe or socket has gone | stop writing |
| `TimedOut` | a deadline passed | try again or give up |
| `InvalidInput` | an argument the system refuses (a negative seek) | a mistake in the program |
| `Other` | any other error of the system | report `describe(e)` |
| `Eof` | a function that reads one unit (a line, a byte) found none | the normal end of a loop |
| `UnexpectedEof` | the input ended inside something that had to be whole | the data is cut short |
| `WriteZero` | a writer took no bytes | the destination is full or closed |
| `InvalidData(what)` | the bytes are not what was asked for (a line that is not UTF-8) | report it; read bytes if any bytes may come |
| `TooLong(limit)` | a line or token past the scanner's limit | raise `max_token`, or refuse the input |

Those from the system carry its number: `NotFound(code)`.

```mete
const io := @import("std").io

fn first_line[R: io.BufRead](r: mut R) -> str {
	io.read_line(r) else |e| match e {
		Eof => "(empty)"
		_ => "(failed: {io.describe(e)})"
	}
}

fn main() {
	let mut some := io.Buffer.from_str("hello\nworld\n")
	let mut none_left := io.Buffer.new()
	print(first_line(some))                     // hello
	print(first_line(none_left))                // (empty)
}
```

## Not here {#std-io.not}

| Looked for | Is |
|---|---|
| `println`, `printf`, `format!` | `print(x)` and `"{x}"` in any string; formats in [std.fmt](#std-fmt) |
| `print(a, b)` | one argument: `print("{a} {b}")` |
| `print` without a line break | `io.write_str(out, s)` with `let mut out := io.stdout()` |
| `input()`, `readline()`, `scanf` | `io.prompt("? ")`, `io.read_line(stdin)`, a word scanner and `parse_int` |
| opening a file | `std.fs`: `fs.read_string(path)`, `fs.open(path)`, `fs.create(path)` |
| `Read::bytes()`, a loop over bytes | `io.read_byte(r)` until `Eof`, or `read_all` and a loop over the array |
| `BufReader::new(f)` | `io.buf_reader(f)`: the function knows the type |
| `io.Reader` as a parameter's type | a generic parameter: `fn f[R: io.Reader](r: mut R)` |
| async reads | a blocking read in a task ([concurrency](#concurrency)) |
