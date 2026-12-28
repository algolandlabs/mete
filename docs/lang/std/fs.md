# std.fs {#std-fs}

`std.fs` is files and folders: reading and writing, metadata, listing,
moving, links, temporary files, watching for changes. A failure is an
`io.IoError` that says its kind. `mete doc std.fs` lists every item.

```mete
const fs := @import("std").fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-fs-")
	defer fs.remove_all(dir) else {}
	try fs.write_string("{dir}/a.txt", "one\ntwo\n")
	print(len(try fs.read_lines("{dir}/a.txt")))      // 2
	print((try fs.stat("{dir}/a.txt")).size)          // 8
	print(fs.exists("{dir}/b.txt"))                   // false
}
```

A path is a text. One that is not absolute is looked for from the folder
the program was started in, not the one its file is in. Paths are put
together with [std.path](#std-path).

## A whole file {#std-fs.whole}

| Call | Does |
|---|---|
| `fs.read_string(p)` | the text; a file that is not UTF-8 is `InvalidData` |
| `fs.read_lines(p)` | its lines, without their ends |
| `fs.read_file(p)` | the bytes, `[..]u8` |
| `fs.write_string(p, text)`, `fs.write_file(p, bytes)` | makes the file, or puts this in place of what was there |
| `fs.append_string(p, text)`, `fs.append_file(p, bytes)` | adds at the end, makes the file if it is missing |
| `fs.write_atomic_string(p, text)`, `fs.write_atomic(p, bytes)` | the same as writing, in one step: who reads meanwhile sees the old text or the new, never a half, and so does the disk after a crash |

For settings and other files that must not be lost take `write_atomic`.

## An open file {#std-fs.open}

For a file too large to hold, or one read in parts. `fs.File` is an
`io.Reader`, `io.Writer` and `io.Seeker`; read and write it through a
buffer, or each small piece is a call to the system. It is closed when
it goes out of scope.

```mete
const std := @import("std")
const fs := std.fs
const io := std.io

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-fs-")
	defer fs.remove_all(dir) else {}
	{
		let mut out := io.buf_writer(try fs.create("{dir}/n.txt"))
		for i in 0..1000 {
			try io.write_line(out, "{i}")
		}
		try out.flush()
	}
	let input := io.buf_reader(try fs.open("{dir}/n.txt"))
	let mut sum := 0
	for line in io.lines(input) {
		sum += line.parse_int() else 0
	}
	print(sum)                                  // 499500
}
```

`fs.open(p)` reads, `fs.create(p)` writes and empties what was there,
`fs.open_append(p)` writes at the end; anything else is
`fs.open_with(p, fs.OpenOptions{…})`: `create_new: true` fails when the
file exists. `file.lock(mode)` keeps other programs that ask for the lock
away.

`file.read_at(at, buf)` and `file.write_at(at, data)` take the place in the
file and leave the position alone (Windows moves it), so several tasks may
read one file at once.

To keep data through a loss of power: `file.sync()` waits until the drive
itself has it (on macOS some milliseconds: its cache is emptied too),
`file.sync_data()` the same without the times, and `fs.sync_dir(dir)` keeps
the name of a file that was made, renamed or removed in `dir`. When a `sync`
fails the data may be lost, and a second one that succeeds does not say
otherwise.

## Folders {#std-fs.dirs}

```mete
const std := @import("std")
const fs := std.fs
const path := std.path

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-fs-")
	defer fs.remove_all(dir) else {}
	try fs.create_dir_all("{dir}/src/ui")
	try fs.write_string("{dir}/src/main.mete", "")
	try fs.write_string("{dir}/src/ui/page.mete", "")
	for e in try fs.read_dir("{dir}/src") {
		print("{e.name} {e.is_dir()}")          // ui true
	}
	for e in try fs.walk(dir, fs.WalkOptions{}) {
		if e.is_file() {
			print(try path.rel(dir, e.path))    // src/ui/page.mete
		}
	}
	print(len(try fs.glob("{dir}/**/*.mete")))  // 2
}
```

| Call | Does |
|---|---|
| `fs.create_dir_all(p)` | the folder and those above it; one that exists is fine |
| `fs.create_dir(p)` | one folder; an error when it exists |
| `fs.read_dir(p)` | what is in it, by name |
| `fs.walk(p, options)` | everything below; `WalkOptions{max_depth: 1}`. One folder that may not be read makes it an error; to go on, go down yourself with `read_dir` |
| `fs.glob(pattern)` | the paths that match `*`, `?`, `[a-z]`, `**` |
| `fs.remove_file(p)`, `fs.remove_dir(p)` | a file; an empty folder |
| `fs.remove_all(p)` | `p` and all that is in it, with no question; nothing when it is missing |
| `fs.rename(a, b)`, `fs.copy_file(a, b)`, `fs.copy_all(a, b)` | moves, copies a file, copies a folder; a file at `b` is replaced |

## What the system knows {#std-fs.meta}

`fs.stat(p)` gives `size`, `modified` (nanoseconds since 1970:
`time.Time.from_unix_nanos`), `mode`, `is_file()`, `is_dir()`; `fs.lstat`
says it of a link itself. `fs.exists`, `fs.is_file`, `fs.is_dir` answer
with a `bool`. Do not ask first and open then: between the two the file
may go. Open it, and look at the error.

## Temporary files, changes {#std-fs.more}

- `fs.create_temp_dir(prefix)` makes a new folder and gives its path;
  delete it yourself with a `defer`. In a test, `testing.tmp()` does both.
- `fs.watch(paths)` gives a `Watcher`: `watcher.wait()` waits and gives the
  changes, each with a `path` and a `kind`.

## Errors {#std-fs.errors}

| `io.IoError` | Usually |
|---|---|
| `NotFound(_)` | the path is wrong, or starts in another folder than you think: print `fs.absolute(p)` |
| `PermissionDenied` | |
| `AlreadyExists` | `create_dir`, or `create_new` |
| `IsDirectory`, `NotDirectory` | a folder read as a file; a path through a file |
| `InvalidData(what)` | text that is not UTF-8: `read_file` gives the bytes |
| `NoSpace` | the disk is full |
| `Other(code)` | the system's own number, such as a folder that is not empty |

`io.describe(e)` is a line for the user; it has no path in it, so add
one:

```mete
const std := @import("std")
const fs := std.fs

fn load(path: str) -> ?str {
	fs.read_string(path) else |e| {
		match e {
			NotFound(_) => print("{path}: not there")       // /nowhere/a.txt: not there
			_ => print("{path}: {std.io.describe(e)}")
		}
		return none
	}
}

fn main() {
	print(load("/nowhere/a.txt"))               // none
}
```

## Edge cases {#std-fs.edges}

| Case | What happens |
|---|---|
| `~/a.txt` | a folder named `~`: put `os.home_dir()` there |
| `write_string` into a folder that is missing | `NotFound`: `create_dir_all(path.dir(p))` first |
| `\r\n` at the ends of lines | `read_lines` takes both off; `read_string` leaves them |
| an empty file | `""`, and no lines |
| `rename` to another disk | an error: copy, then remove |
| `glob` that matches nothing | an empty list, not an error |
| a write to a file opened with `fs.open` | an error: it is open for reading |
| a `BufWriter` that is not flushed | flush it: an error of the last write is seen only there |

## On Windows {#std-fs.windows}

Programs behave as on the other systems where Windows lets them:

- Paths take `/` and `\`, and may be longer than 260 characters. Only the
  current folder (`set_current_dir`) keeps that limit.
- An open file can be renamed, deleted and replaced (`write_atomic`); who
  has it open keeps the old content. On a disk that cannot do it (FAT, some
  network disks) a deleted name goes when the file is closed, and a rename
  over an open file is `PermissionDenied`.
- A lock (`File.lock`) stops only those who ask for one.
- `watch` is told by the system. A folder that cannot be watched (some
  network disks) is looked at every 100 ms.

What is different:

- There are no permission bits. `mode` is 0o666 for a file, 0o444 for one
  that may only be read, 0o777 for a folder; `set_permissions` keeps one
  bit, whether the owner may write, and does nothing to a folder. What is
  made is as open to others as the folder it is in.
- `user` and `group` are 0.
- Times are kept in units of 100 ns.
- `symlink` needs the developer mode or an administrator, else it is
  `PermissionDenied`. A link to a folder is made only when the target is a
  folder at that moment. `read_link` reads junctions too.
- A path that goes through a file (`a.txt/b`) is `NotFound`, not
  `NotDirectory`.
- A file opened only to append cannot be locked or cut: open it to read or
  to write as well.
- A name that is not valid UTF-16 is listed with `U+FFFD` in it, and cannot
  be opened by that name.

## Not here {#std-fs.not}

| Looked for | Is |
|---|---|
| `open(p).read()`, `fs.readFileSync`, `os.ReadFile` | `fs.read_string(p)`, `fs.read_file(p)` |
| `with open(…)` , `defer f.Close()` | a file closes itself; `file.close()` tells whether that worked |
| `os.path.exists`, `os.path.getsize` | `fs.exists(p)`, `(try fs.stat(p)).size` |
| `os.path.join`, the extension of a name | `std.path` |
| `mkdir -p` | `fs.create_dir_all` |
| `chmod` | `fs.set_permissions(p, 0o755)` |
| the time as a date | `time.Time.from_unix_nanos(m.modified)` |
| memory-mapped files | not in std |
| JSON, TOML, CSV files | `fs.read_string`, then the [encoding](#std-encoding) |
