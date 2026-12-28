# std.compress {#std-compress}

`std.compress` makes data smaller and opens it again: gzip, zlib and raw
DEFLATE. `mete doc std.compress` lists every item.

```mete
const std := @import("std")
const compress := std.compress

fn main() -> ! {
	let text := "salom ".repeat(1000)
	let packed := compress.gzip(text.bytes(), 6)
	print(len(packed) < 100)                    // true
	let back := try compress.gunzip(packed, 1000000)
	print(len(back))                            // 6000
}
```

| Format | Packs | Opens |
|---|---|---|
| gzip: files `.gz`, HTTP | `gzip(data, level)` | `gunzip(data, max_size)` |
| zlib: png, git | `zlib_compress(data, level)` | `zlib_decompress(data, max_size)` |
| DEFLATE with no header: zip | `deflate(data, level)` | `inflate(data, max_size)` |

The level is 0 (not packed) to 9 (smallest); 6 is the usual one. Opening
asks for the largest size you will take: a few bytes can open into
gigabytes.

## Streams {#std-compress.streams}

`GzipReader` and `GzipWriter` pack while data flows, over any reader or
writer. `finish` ends the stream; without it the file is cut short.

```mete
const std := @import("std")
const compress := std.compress
const fs := std.fs
const io := std.io

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-gz-")
	defer fs.remove_all(dir) else {}
	let mut out := compress.GzipWriter[fs.File].new(try fs.create("{dir}/log.gz"), 6)
	for i in 0..3 {
		try io.write_line(out, "line {i}")
	}
	try out.finish()

	let input := io.buf_reader(compress.GzipReader[fs.File].new(try fs.open("{dir}/log.gz")))
	for line in io.lines(input) {
		print(line)                             // line 2
	}
}
```

## Errors {#std-compress.errors}

| `compress.Error` | When |
|---|---|
| `Truncated` | the data ends too early, or is too short to be packed data |
| `BadWrapper(why)` | not gzip (or zlib), or the checksum at the end does not fit |
| `Corrupt(why)` | damaged inside |
| `TooLarge` | more than `max_size` |

`compress.describe(e)` is a line for the user. A `GzipReader` fails with
an `io.IoError`, and its `problem` says which of these it was.

## Not here {#std-compress.not}

| Looked for | Is |
|---|---|
| `.zip`, `.tar`, `.tar.gz` | [std.archive](#std-archive) |
| Brotli, Zstandard, LZ4, xz | not in std |
| compressed answers of a server | `http.middleware.compress`; the HTTP client opens them itself |
