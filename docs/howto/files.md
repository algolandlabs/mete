# Read and write files {#howto-files}

```mete
const std := @import("std")
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("howto-")
	defer fs.remove_all(dir) else {}
	let path := "{dir}/notes.txt"

	try fs.write_string(path, "bir\nikki\n")
	try fs.append_string(path, "uch\n")
	for i, line in try fs.read_lines(path) {
		print("{i + 1}: {line}")                // 3: uch
	}
	let text := fs.read_string("{dir}/none.txt") else "default"
	print(text)                                 // default
}
```

A file that must not be half written (settings, a database) goes through
`fs.write_atomic_string`. Bytes: `fs.read_file`, `fs.write_file`.

## A large file, line by line {#howto-files.large}

```mete
const std := @import("std")
const fs := std.fs
const io := std.io

fn count(path: str, word: str) -> io.IoError!i64 {
	let input := io.buf_reader(try fs.open(path))
	let mut n := 0
	for line in io.lines(input) {
		if line.contains(word) {
			n += 1
		}
	}
	n
}

fn main() -> ! {
	let dir := try fs.create_temp_dir("howto-")
	defer fs.remove_all(dir) else {}
	{
		let mut out := io.buf_writer(try fs.create("{dir}/log.txt"))
		for i in 0..1000 {
			try io.write_line(out, if i % 10 == 0 { "error {i}" } else { "ok {i}" })
		}
		try out.flush()
	}
	print(try count("{dir}/log.txt", "error"))  // 100
}
```

More: [std.fs](#std-fs), [std.io](#std-io).
