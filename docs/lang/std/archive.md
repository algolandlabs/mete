# std.archive {#std-archive}

`std.archive` reads and writes `.zip` and `.tar` (and `.tar.gz`).
`mete doc std.archive` lists every item.

```mete
const std := @import("std")
const archive := std.archive
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-zip-")
	defer fs.remove_all(dir) else {}
	try fs.create_dir_all("{dir}/in/sub")
	try fs.write_string("{dir}/in/a.txt", "one")
	try fs.write_string("{dir}/in/sub/b.txt", "two")

	// A folder into a zip.
	let mut w := archive.zip.writer(try fs.create("{dir}/x.zip"))
	try archive.create_zip(w, "{dir}/in", "")
	try w.close()

	// And out of it.
	let z := try archive.zip.Reader.new(try fs.read_file("{dir}/x.zip"))
	let done := try archive.extract_zip(z, "{dir}/out", archive.ExtractOptions{})
	print("{done.files} files, {done.dirs} folder")     // 2 files, 1 folder
	print(try fs.read_string("{dir}/out/sub/b.txt"))    // two
}
```

`ExtractOptions{strip_components: 1}` drops the first folder of every
name, `overwrite: true` replaces files that are there. No entry gets out
of the folder: a name with `..` in it is an error.

## Zip {#std-archive.zip}

A `zip.Reader` has the whole file in memory. `z.entries` are its entries
(`name`, `size`, `kind`, `modified`), `z.read_name(name, max_size)` the
data of one. A writer takes them one by one:

```mete
const std := @import("std")
const zip := std.archive.zip
const io := std.io

fn main() -> ! {
	let mut w := zip.writer(io.Buffer.new())
	try w.create("docs/a.txt")
	try io.write_str(w, "salom")
	try w.close()

	let z := try zip.Reader.new(w.inner.bytes().clone())
	for entry in z.entries {
		print("{entry.name} {entry.size}")      // docs/a.txt 5
	}
	print(try std.unicode.utf8.from_bytes(try z.read_name("docs/a.txt", 1000)))      // salom
	print(z.read_name("b.txt", 1000))           // ZipError.NotFound(name: "b.txt")
}
```

## Tar {#std-archive.tar}

A tar is read from front to back: `next()` gives an entry's header, then
the reader itself is an `io.Reader` of its data. `.tar.gz` is a tar in a
gzip stream.

```mete
const std := @import("std")
const tar := std.archive.tar
const compress := std.compress
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-tar-")
	defer fs.remove_all(dir) else {}
	let file := try fs.create("{dir}/x.tar.gz")
	let mut w := tar.writer(compress.GzipWriter[fs.File].new(file, 6))
	try w.add(tar.Header.file("a.txt", 5), "salom".bytes())
	try w.close()
	try w.inner.finish()

	let mut r := tar.reader(compress.GzipReader[fs.File].new(try fs.open("{dir}/x.tar.gz")))
	while true {
		let header := (try r.next()) else { break }
		let data := try r.read_entry(1000)
		print("{header.name} {len(data)}")      // a.txt 5
	}
}
```

`archive.create_tar(w, dir, prefix)` and `archive.extract_tar(r, dir,
options)` do a whole folder; `tar.open_gz(bytes, max_size)` opens a small
`.tar.gz` in memory.

## Errors {#std-archive.errors}

| Error | When |
|---|---|
| `ArchiveError.Exists(path)` | the file is there and `overwrite` is off |
| `ArchiveError.Unsafe(name, why)` | an entry that would land outside the folder |
| `ArchiveError.Io(path, err)`, `Zip(err)`, `Tar(err)` | the disk; the archive |
| `ZipError.NotZip`, `TarError.BadChecksum` | not such a file at all |
| `ZipError.Encrypted(name)`, `UnsupportedMethod` | a password, a packing this package does not open |
| `ZipError.TooLarge` | more than the `max_size` you gave |
| `TarError.WrongSize` | a header said another size than the data has |

## Edge cases {#std-archive.edges}

| Case | What happens |
|---|---|
| `close()` forgotten | the archive has no end and cannot be read |
| a zip made twice from the same files | the same bytes: `zip.writer` writes no time of its own; `create_zip` keeps the files' times |
| permissions | kept, but setuid and its like are dropped |
| the entry a `strip_components` leaves without a name | in `skipped` of the report |

## Not here {#std-archive.not}

| Looked for | Is |
|---|---|
| `.gz` alone | [std.compress](#std-compress) |
| `.7z`, `.rar`, `.tar.xz`, `.tar.zst` | not in std |
| zip with a password | not in std |
