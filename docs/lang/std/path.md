# std.path {#std-path}

`std.path` works on file paths as text. It never looks at the disk: a `..`
is resolved by the text alone.

| Function | What it gives |
|---|---|
| `path.join(parts)` | the parts as one clean path; empty ones are skipped |
| `path.clean(p)` | the shortest equal path: no `.`, no double separators, `a/..` gone |
| `path.split(p)`, `path.dir(p)`, `path.base(p)` | the folder and the name; one of them |
| `path.ext(p)`, `path.stem(p)`, `path.with_ext(p, "md")` | the extension with its `.`, the name without it, another one |
| `path.components(p)` | the root, when there is one, then the names |
| `path.is_abs(p)`, `path.volume(p)` | whether it starts at a root; the drive or network share |
| `path.is_local(p)` | whether `p`, joined to a folder, stays in it; for names from outside |
| `path.rel(base, target)` | `RelError!str`: the way from one folder to a path |
| `path.has_prefix(p, dir)`, `path.strip_prefix(p, dir)` | whether `p` is in `dir`; the rest of it, or `none` |
| `path.matches(pattern, name)` | `PatternError!bool`: `*`, `?`, `[a-z]` |
| `path.SEP`, `path.is_sep(c)` | the separator that is written; whether a byte is one |

```mete
const path := @import("std").path

fn main() {
	print(path.posix.join(["src", "..", "docs", "a.md"]))      // docs/a.md
	print(path.stem("notes.tar.gz"))                           // notes.tar
	print(path.with_ext("notes.txt", "md"))                    // notes.md
}
```

## Two kinds of paths {#std-path.kinds}

The functions work by the rules of the system the program is built for:
`/` on macOS and Linux, Windows' own rules on Windows. `path.posix` and
`path.windows` are the same functions by one of the two on every system.
Names in a URL or an archive have `/` wherever the program runs: use
`path.posix` for them.

## Windows' paths {#std-path.windows}

- `/` and `\` both separate names; results are written with `\`.
- A path may start with a drive (`C:`), a network share
  (`\\server\share`) or a name of the system's own (`\\?\C:`):
  `path.volume` gives it.
- `C:\a` is absolute. `C:a` starts at the current folder of that drive and
  `\a` at the root of the current one: neither is absolute.
- Names are compared in any case of letters by `rel`, `has_prefix` and
  `strip_prefix`. There is no way from one drive to another: `MixedRoots`.
- `is_local` refuses names that are not a file's own there: devices (`con`,
  `nul.txt`), a `:`, a dot or a space at the end.
- In a pattern `\` is a separator and escapes nothing: `[*]` is a star.

```mete
const win := @import("std").path.windows

fn main() {
	print(win.join(["C:\\Users", "ali/notes", "..", "a.txt"]))    // C:\Users\ali\a.txt
	print(win.volume("\\\\server\\share\\x"))                     // \\server\share
	print(win.is_abs("C:a"))                                      // false
	print(win.has_prefix("C:\\Users\\ali", "c:/users"))           // true
}
```

## Edge cases {#std-path.edges}

| Case | Is |
|---|---|
| `path.join(["a", "/b"])` | `a/b`: a later part never starts over |
| `path.join(["", "x"])` | `x` |
| `path.clean("")` | `.` |
| `path.ext(".bashrc")`, `path.ext("a")` | `""` |
| `path.ext("a.tar.gz")` | `.gz` |
| `path.base("/")` | `/` |
| `path.is_local("../x")` | `false`: check a name from outside with it before joining |
| `~` | a letter like any other: `os.home_dir()` |

## Not here {#std-path.not}

| Looked for | Is |
|---|---|
| `Path` objects, `PathBuf` | paths are `str`; `"{dir}/{name}"` is fine too |
| `os.path.exists`, `Path.exists()` | `fs.exists(p)` |
| `os.path.abspath`, `realpath` | `fs.absolute(p)`, `fs.canonicalize(p)` (follows links) |
| `glob.glob` | `fs.glob(pattern)`; `path.matches` tests a name |
| `__file__`, `__dirname` | `os.executable()`, or `@embedFile` for a file of the source |
