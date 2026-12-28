# Walk a folder {#howto-folders}

The sizes of the files of a folder, by their ending:

```mete
const std := @import("std")
const fs := std.fs
const path := std.path

fn sizes(root: str) -> std.io.IoError!map[str]i64 {
	let mut out: map[str]i64 = {}
	for e in try fs.walk(root, fs.WalkOptions{}) {
		if e.is_file() {
			out[path.ext(e.name)] = (out.get(path.ext(e.name)) else 0) + (try fs.stat(e.path)).size
		}
	}
	out
}

fn main() -> ! {
	let dir := try fs.create_temp_dir("howto-")
	defer fs.remove_all(dir) else {}
	try fs.create_dir_all("{dir}/src/ui")
	try fs.write_string("{dir}/src/a.mete", "12345")
	try fs.write_string("{dir}/src/ui/b.mete", "123")
	try fs.write_string("{dir}/readme.md", "1")
	for ext, n in try sizes(dir) {
		print("{ext} {n}")
	}
	print((try sizes(dir))[".mete"])            // 8
}
```

Only one folder: `fs.read_dir(p)`. By a pattern: `fs.glob("src/**/*.mete")`.
More: [folders](#std-fs.dirs), [paths](#std-path).
