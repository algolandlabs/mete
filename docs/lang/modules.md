# Modules and packages {#modules}

Level: intermediate. Read first: [functions](#functions), [structs](#structs).

A file is a module. A module is used like a struct: its `pub`
declarations are its members, reached with `.`. There is no `import`
statement, no `as` and no `from`: `const`, `@import` and `.` do all of it.

| Syntax | Meaning |
|---|---|
| `const m := @import("path")` | bind a module (or a package) to a name |
| `m.name` | a `pub` member of the module |
| `pub` | export a declaration or a struct field / method |
| `@embed("path")` | a file's bytes, built into the program |

## Importing {#modules.import}

`@import(path)` is a compile-time builtin. It returns the module. The
result is bound with `const`, like any other compile-time value, and the
name is free: bind the whole module, one module of a package, or a single
function or type.

```mete
const std := @import("std")                 // the standard library
const math := @import("std").math           // one module of it
const clock := std.time                     // the same, through `std`
const sqrt := @import("std").math.sqrt      // a single function

fn main() {
	print(math.sqrt(4.0))                   // 2.0
	print(sqrt(9.0))                        // 3.0
	let start := clock.now()
	print("started")                        // started
}
```

Builtins need no import: `print`, `len`, `panic`, `assert`,
`breakpoint`.

`@name(...)` is always a compiler builtin, evaluated at compile time where
possible (`@import`, `@embed`, `@cImport`, `@sizeOf`, `@typeOf`, ...).
Plain builtins have no `@`.

Script mode works with imports too: a file with
`const math := @import("std").math` at the top and no `main`.

```mete
const math := @import("std").math

print(math.sqrt(16.0))                      // 4.0
```

## A project of several files {#modules.files}

The compiler needs only the entry file named in `mete.toml`
(`entry = "main.mete"`, the default) and follows imports from there.
A `src/` folder is not required; a big project may use one by choice.
A module is only compiled if something reaches it.

A project laid out like this:

```
shapes_demo/
	mete.toml           [package] name, version, entry = "main.mete"
	main.mete           the entry file
	geometry.mete       @import("geometry.mete")
	stats/
		summary.mete    @import("stats/summary.mete")
	text/               a package of its own (it has a mete.toml)
		mete.toml
		lib.mete        its root file: @import("./text")
		pad.mete
	banner.txt          @embed("banner.txt")
```

`geometry.mete` exports what other files may use:

```mete {.fragment}
const math := @import("std").math

pub const ORIGIN := Vec2{x: 0.0, y: 0.0}

// Public fields: other modules can build it with a literal.
pub struct Vec2 {
	pub x: f64
	pub y: f64

	pub fn len(self) -> f64 {
		hypot(self.x, self.y)
	}
}

// A private field: other modules must use `new`.
pub struct Counter {
	count: i64

	pub fn new() -> Counter {
		Counter{count: 0}
	}

	pub fn inc(mut self) {
		self.count += 1
	}

	pub fn get(self) -> i64 {
		self.count
	}
}

// Private: only usable inside geometry.mete.
fn hypot(a: f64, b: f64) -> f64 {
	math.sqrt(a * a + b * b)
}
```

`main.mete` uses it:

```mete {.fragment}
const geometry := @import("geometry.mete")
const Vec2 := @import("geometry.mete").Vec2
const summary := @import("stats/summary.mete")

fn main() {
	let a := Vec2{x: 3.0, y: 4.0}           // public fields: literal ok
	let b := geometry.Vec2{x: 0.0, y: 1.0}  // the same type, longer name
	print(a.len())                          // 5.0
	let mut c := geometry.Counter.new()
	c.inc()
	print(c.get())                          // 1
}
```

## pub {#modules.pub}

`pub` marks what a module exports: functions, structs, enums, errors,
constants, struct fields and functions inside structs. Everything else is
private to its file. A struct with any private field can only be built
inside its own module.

The standard library is a set of modules like any other, so its private
parts show the rule in one file: `rand.splitmix` is a private function,
and `mem.Tracker` has a private field `allocator`.

```mete
const mem := @import("std").mem
const rand := @import("std").rand

fn main() {
	let t := mem.Tracker.new(context.allocator)     // the public way
	// rand.splitmix(1)                             // ERROR: `splitmix` is private to rand
	// let h := t.allocator                         // ERROR: field `allocator` is private
	// let u := mem.Tracker{allocator: context.allocator}    // ERROR: `Tracker` has private fields, use `mem.Tracker.new()`
	print("ok")                                     // ok
}
```

Re-exporting is `pub` on an import:

```mete {.fragment}
pub const Vec2 := @import("geometry.mete").Vec2
```

## Paths {#modules.paths}

| Path | Means |
|---|---|
| `"std"` | the standard library |
| `"plot"` | a dependency from `mete.toml` |
| `"geometry.mete"` | a file, relative to the importing file |
| `"stats/summary.mete"` | a file in a folder |
| `"../util.mete"` | allowed, but never outside the package root |
| `"./text"` | a package: a folder with a `mete.toml` |
| `"std/encoding"` | a package inside another one |

The rule: a path that ends in `.mete` is a file. A path that starts with
`./` or `../` is a package folder. Otherwise it is a package name, and
what follows its first `/` is a package folder inside it.

Circular imports are a compile error, between files and between packages.

## Packages {#modules.packages}

A package is a folder with a `mete.toml`. `@import` of the folder gives
its root file, `lib.mete`. The root file is a module like any other and
shows the package's files by re-exporting them:

```mete {.fragment}
// text/lib.mete
pub const pad := @import("pad.mete")
```

```mete {.fragment}
const text := @import("./text")
const pad := @import("./text").pad

fn main() {
	print(text.pad.left("7", 3, "0"))       // 007
	print(pad.left("7", 3, "0"))            // 007
}
```

Files of a package import each other by relative path, as in a plain
project. A package inside a package is shown the same way, explicitly
(`pub const encoding := @import("./encoding")` in std's `lib.mete`), so
`@import("std").encoding.json` and `@import("std/encoding").json` are the
same module. Nothing becomes visible only because a folder exists.

`entry` in `[package]` is for programs; a package that is only imported
needs just `lib.mete`. A package has its own dependencies: it sees the
ones in its own `mete.toml`, not its importer's.

### What of a package is read {#modules.packages.read}

A program pays for what it uses of a package it depends on (`std`, a
`vendor` package, a `[dependencies]` package). A member of such a
package that is an import, `pub const json := @import("./json")`, is
read and checked when the program names it: `std.encoding.json`,
`@import("std").encoding.json`, or the bare name in the file that
declares it. A member nothing names is not read, and an error inside it
is not reported: `@import("std")` costs what the program uses of the
library, not the library.

A function of a member that is read has its types checked, called or
not. What is checked of the body after that (moves, borrows, a variable
read before it has a value) is checked when the program reaches the
function: such an error in a dependency's function the program does not
use is reported by `mete check` and `mete test` in that package, not in
every program that depends on it.

The project's own files are always read and checked whole, named or
not, and so is a package a command is given: `mete test lib/std` and
`mete doc` see all of `std`.

What a program means does not depend on this: a member that is named
is there, with everything it needs.

### Where packages come from {#modules.package-sources}

| Path | Where |
|---|---|
| `"./text"` | a folder inside the importing package; it needs its own `mete.toml`, and leaving the package root is an error |
| `"plot"` | `[dependencies]` of `mete.toml`; `{ path = "../plot" }` for a package elsewhere on disk, `{ git = "URL", tag = "v1.2.0" }` for one in a repository |
| `"std"` | the standard library, itself a package whose parts (`std/encoding`, `std/net`, ...) are packages |
| `"vendor/raylib"` | a binding to an outside C library, bundled with the compiler (`lib/vendor/raylib`) |

`vendor` is a folder of packages, not a package: `"vendor"` alone is an
error. Its packages bring their own `[c]` setup, and the bundled ones the
C library's source, compiled with the program. `[vendor.raylib]` in the
project's `mete.toml` asks for another version of it.

`std` and `vendor` always mean the bundled packages: a dependency with
either name is an error in `mete.toml`.

```
[package]
name = "shapes_demo"
version = "0.1.0"
entry = "main.mete"

[dependencies]
plot = { path = "../plot" }                                      # @import("plot")
units = { git = "https://example.com/units", tag = "v1.2.0" }   # @import("units")
```

`mete add` writes such a line and fetches the package with all it needs; how
versions are chosen and where they are kept: `mete doc '#build-test.packages'`.

## A file per target {#modules.targets}

A file can have versions for targets. `@import("name.mete")` takes the
first of these that exists, for the target being built:

| File | Target |
|---|---|
| `name_<os>_<arch>.mete` | `name_linux_x86_64.mete`, `name_macos_aarch64.mete` |
| `name_<os>.mete` | `name_linux.mete`, `name_windows.mete` |
| `name_bsd.mete` | FreeBSD, OpenBSD, NetBSD |
| `name_unix.mete` | macOS, Linux and the BSDs |
| `name.mete` | any |

OS names: `macos`, `linux`, `windows`, `freebsd`, `openbsd`, `netbsd`,
`none` (bare metal), `wasi`, `wasip2` (WASI 0.2; a `name_wasi.mete` serves it
too), `web` (WebAssembly in a browser, `wasm32-unknown-unknown`). Arch names are as in the target triple
(`aarch64`, `x86_64`, `thumbv7em`). When none exists, the error names the
target and the versions there are.

The target is the machine's, the profile's `target`, or
`--target <triple>`, which wins: `mete check --target
x86_64-unknown-linux-gnu` checks the program as it is on Linux. A
generated C binding is one file per target (`c_linux_x86_64.mete`), since
C types and layouts differ between them. Importing `"name_linux.mete"` by
its full name is a plain file import.

A [profile](#profiles.manifest) that the project's `mete.toml` makes has versions of files too, and they come first:
with `[profile.small]`, `mete build --profile small` takes `name_small_<os>_<arch>.mete`, `name_small_<os>.mete`, ... or
`name_small.mete` before those above. This is for the project's own files, not for its dependencies', and not for the
built-in profiles.

```mete {.fragment}
// platform_unix.mete:    pub const SEP := "/"
// platform_windows.mete: pub const SEP := "\\"
const platform := @import("platform.mete")

fn main() {
	print("separator {platform.SEP}")       // separator /
}
```

## `@embed` {#modules.embed}

`@embed(path)` is a file's bytes, built into the program: a `[]u8` view
of read-only data in the binary. Nothing is read when the program runs
and nothing is copied. The path is a string literal, resolved like a file
`@import`: relative to the file that writes it, never outside the package
root; any kind of file. When there is no such file and the path starts
with `std/` or a dependency's name, it is a file of that package:
`@embed("plot/data/colors.txt")`. The value is a constant
(`const FONT := @embed("font.ttf")`). A missing file, a folder or a path
outside the package is a compile error.

```mete {.fragment}
const banner := @embed("banner.txt")        // []u8

fn main() {
	print("{len(banner)} bytes, starting with {banner[0]}")
}
```

```mete
fn main() {
	let name := "banner.txt"
	// let a := @embed("missing.txt")       // ERROR: cannot find `missing.txt`
	// let b := @embed("../outside.txt")    // ERROR: `../outside.txt` is outside the package
	// let c := @embed(name)                // ERROR: `@embed` takes a string literal
	print(name)                             // banner.txt
}
```

## One name, one meaning {#modules.names}

The declarations at the top level of a file share one namespace: functions,
constants (imports too), types, interfaces and globals. Two of them cannot
have the same name, whatever their kinds; the first one counts.

```mete
const size := 3

// fn size() -> i64 { 3 }           // ERROR: `size` is already the name of a constant
// struct size { }                  // ERROR: `size` is already the name of a constant

fn main() {
	print(size)                     // 3
}
```

A name of the prelude may be declared again: the file's own is meant then.
In a module made from C headers a struct and a function may share a name, as
in C (`struct sigaction` and `sigaction`); `c.sigaction` is the function.

## Edge cases {#modules.edges}

- A module is read once, however many import it: its constants are the same
  ones everywhere.
- What a module imports is its own: `a.mete` importing `b.mete` does not
  give `b` to those who import `a`, unless it says `pub const b := …`.
- A `pub` function may use private types inside; a `pub` struct may have
  private fields, and then only its own module can build one.
- `print` and what else needs no import cannot be taken away: a module's own
  function of the name `len` is called `m.len(x)` from outside.
- `test` blocks of an imported file run with `mete test` of the project,
  and not when the file's importer alone is tested.

## Not here {#modules.not}

| Looked for | In Mete |
|---|---|
| `import x`, `use a::b`, `from a import b` | `const b := @import("a.mete").b` |
| everything of a module (`use a::*`) | the names wanted, one `const` each |
| `mod.rs`, `__init__.py`, `index.ts` | `lib.mete` of a package |
| `internal`, `protected`, `pub(crate)` | `pub` or not |
| running code when a module is imported | a function `main` calls |
| two versions of one package | one a program |

## Open {#modules.open}

- undecided: `pub` means "visible outside the file"; there is no way yet
  to say "visible to the files of this package, but not outside it"
  (possibly `pub(pkg)` later).
