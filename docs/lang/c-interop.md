# C interop {#c}

Level: advanced. Read first: [raw pointers](#memory.pointers), [modules](#modules).

Mete calls C, and C (and every language that can call C) calls Mete. The
Mete toolchain contains a C compiler: C headers are read
directly and C source files can be built as part of a Mete project. There
is no separate binding generator to run and no hand-written declarations
to keep.

| Syntax | Meaning |
|---|---|
| `@cImport("h.h", ..., define: {...})` | a module made from C headers |
| `extern fn f(...) -> T` | a function implemented in C |
| `extern fn f(...) -> T { }` | a Mete function with the C calling convention |
| `extern struct S { }` | a struct with C memory layout |
| `export fn f(...) -> T { }` | a C-ABI symbol in a built library |
| `*any` | C's `void*` |
| `?*T` | a C pointer that may be NULL |

`extern` means "C rules". `export fn` additionally makes the symbol
visible in a built library.

## Importing C headers {#c.import}

`@cImport(headers..., define: {...})` reads C headers at compile time and
returns a module, like `@import`. Functions, structs, enums, constants and
macros that are plain values become its members. Defines for the headers
are given as the named argument `define`.

Function-like C macros are not translated; write a small Mete function
instead.

A macro that is a number has C's type for that literal: `#define
SQLITE_OK 0` is an `int`, so `c.SQLITE_OK` is an `i32`. In the same way
an enum's constants are `int`s, as C uses them: `c.KEY_LEFT` is an `i32`
when every value of its enum fits an `int`. The enum type itself (`c.E`)
keeps the header's backing type.

```mete
const c := @cImport("stdio.h", "stdlib.h", "string.h", "math.h", "time.h")
const z := @cImport("zlib.h", define: {"ZLIB_CONST": "1"})

fn main() {
	let r := c.sqrt(2.0)                    // double sqrt(double)
	let t := c.time(none)                   // NULL is `none`
	c.printf("%d items, %.3f\n", 3, r)      // variadic C functions work
	c.fflush(none)
	print(r > 1.41)                         // true
}
```

The program prints `3 items, 1.414` through C's `printf`.

### C types {#c.types}

| C | Mete |
|---|---|
| `char`, `signed char` | `i8` |
| `unsigned char` | `u8` |
| `short` / `unsigned short` | `i16` / `u16` |
| `int` / `unsigned int` | `i32` / `u32` |
| `long long` / `unsigned long long` | `i64` / `u64` |
| `long` | `c.long` (`i32` or `i64`, depends on the platform) |
| `size_t` / `ptrdiff_t` | `usize` / `isize` |
| `float` / `double` | `f32` / `f64` |
| `bool` | `bool` |
| `T*` | `*T` |
| `void*` | `*any` |
| `const char*` | `*u8` (a C string: zero-terminated bytes) |
| `struct S` | `c.S` (C layout, fields as in C) |
| `enum E` | `c.E` (backing type from the header) |
| `int (*)(int)` | `?extern fn(i32) -> i32` |

## Pointers {#c.pointers}

`*any` is C's `void*`. Any `*T` turns into `*any` when passed; `p as *T`
turns it back. Field access through a pointer needs no `.*`: `p.x` means
`p.*.x`.

A C pointer that may be NULL is `?*T`. Pointers coming from `@cImport`
are `?*T` unless the header says otherwise, so the type system forces
the NULL checks.

A function pointer is a pointer too: `?extern fn(...)`. So `none` passes
C's NULL callback, `*any` turns into `extern fn(...)` with `as` (and
back), and `@ptr(addr)` makes one from an address. A C constant such as
`((sqlite3_destructor_type)-1)` comes out of `@cImport` as:

```mete {.fragment}
pub const SQLITE_TRANSIENT: extern fn(*any) = @ptr(0xFFFFFFFFFFFFFFFF)
```

A cast of 0, such as `((sqlite3_destructor_type)0)`, is C's NULL: `none`
of the nullable type, `?extern fn(*any)`.

## Declaring C functions by hand {#c.extern}

`extern fn` without a body declares one function that exists in C; it is
linked at build time.

`extern fn` with a body is a Mete function with the C calling
convention. It can be passed to C as a callback. Its signature may only
use C-compatible types.

`extern struct` lays out its fields exactly as C would, so the struct can
be passed to and from C.

```mete
const c := @cImport("stdlib.h")

extern fn strlen(s: *u8) -> usize
extern fn getenv(name: *u8) -> ?*u8          // NULL comes back as `none`

extern fn cmp_f64(a: *any, b: *any) -> i32 {
	let x := (a as *f64).*
	let y := (b as *f64).*
	if x < y { -1 } else if x > y { 1 } else { 0 }
}

fn main() {
	print(strlen("Mete".c_str()))           // 4
	let mut data := [3.5, -1.0, 2.25, 0.0]
	c.qsort(&data[0], len(data) as usize, @sizeOf(f64) as usize, cmp_f64)
	print(data[0])                          // -1.0
	print(data[3])                          // 3.5
}
```

## Strings {#c.strings}

C wants zero-terminated bytes. `s.c_str()` gives a `*u8` that is valid
until the end of the current block; it may copy if `s` has no
terminating zero. Coming back, `str.from_c(p)` copies the bytes into an
owned Mete `str`.

```mete
const c := @cImport("string.h")

extern fn getenv(name: *u8) -> ?*u8

fn main() {
	let name := "Mete"
	print(c.strlen(name.c_str()))           // 4
	if let home := getenv("HOME".c_str()) {
		let h := str.from_c(home)
		print(len(h) > 0)                   // true
	}
}
```

Text with a length and no zero byte is a view first
([`p.slice(n)`](lowlevel.md#lowlevel.pointers)), then checked UTF-8:

```mete
export fn letters(p: *u8, n: i64) -> i64 {
	let text := str.from_utf8(p.slice(n)) else return -1
	text.char_count()
}

fn main() {
	print(letters("héllo".c_str(), 3))      // 2
}
```

## Output {#c.output}

`print` writes to the program's own standard output, not to C's stdio
(`printf`, `puts`). Each keeps its own order, but the two are separate
streams, as in Rust: into a pipe or a file, what the program printed
comes out when its `main` ends and what C printed when the process exits.
C code that must interleave with `print` writes through the program
(an `export fn` it calls) or flushes its own stdio (`fflush(stdout)`).

## C memory {#c.memory}

Everything that crosses into C is layer 3 (raw memory): no ownership and
no bounds checks. Memory from C is freed the C way. Mete values passed as
`&x` must stay alive while C uses them.

```mete
const c := @cImport("stdio.h", "stdlib.h")

fn main() {
	let raw := c.malloc(256) else panic("out of memory")   // ?*any -> *any
	let buf := raw as *u8
	defer c.free(raw)
	c.snprintf(buf, 256, "pi=%.2f", 3.14159)
	print(str.from_c(buf))                  // pi=3.14
}
```

## C structs {#c.structs}

A C struct from a header is `c.S`. A variable of it declared without a
value is zero-initialized. An `extern struct` of our own goes to C
unchanged.

```mete
const c := @cImport("time.h")

extern struct Vec3 {
	x: f64
	y: f64
	z: f64
}

fn scale(v: *Vec3, k: f64) {
	v.x *= k                    // field through a pointer: same as v.*.x
	v.y *= k
	v.z *= k
}

fn main() {
	let mut tm: c.tm
	tm.tm_year = 2026 - 1900
	tm.tm_mon = 9               // October (0-based in C)
	tm.tm_mday = 30
	let stamp := c.mktime(&tm)
	print(stamp > 0)                        // true

	let mut v := Vec3{x: 3.0, y: 4.0, z: 0.0}
	scale(&v, 2.0)
	print(v.y)                              // 8.0
}
```

## Exporting a library {#c.export}

`export fn` makes a C-ABI symbol in the built library. Every `export fn`
must use C-compatible types: numbers, `bool`, pointers, `extern struct`,
`extern fn`.

| Command | Builds |
|---|---|
| `mete build --lib` | `libgeom.so` / `.dylib` / `.dll`, `libgeom.a`, and `geom.h` |
| `mete build --lib --python` | the same, and `geom.py`, ready to `import geom` |

Of a project they are in `build/PROFILE/MODE/`, with the package's name; with [`[lib]`](#manifest.lib) in
`mete.toml` a plain `mete build` makes them too. `-o DIR/NAME` names another place.

The header is generated from the `export fn`s and `extern struct`s.
Other languages (Go, Rust, Swift, Node) use the generated C header.

```mete
extern struct Vec3 {
	x: f64
	y: f64
	z: f64
}

export fn vec3_len(v: Vec3) -> f64 {
	(v.x ** 2 + v.y ** 2 + v.z ** 2) ** 0.5
}

export fn vec3_scale(v: *Vec3, k: f64) {
	v.x *= k
	v.y *= k
	v.z *= k
}

fn main() {
	let mut v := Vec3{x: 3.0, y: 4.0, z: 0.0}
	vec3_scale(&v, 2.0)
	print(vec3_len(v))                      // 10.0
}
```

The generated `geom.h`:

```c
typedef struct Vec3 Vec3;
struct Vec3 { double x; double y; double z; };
double vec3_len(Vec3 v);
void   vec3_scale(Vec3 *v, double k);
```

The generated `geom.py`:

```python
import geom
geom.vec3_len(geom.Vec3(3.0, 4.0, 0.0))    # 5.0
```

A `*u8` parameter takes `bytes` or `str` (as UTF-8): the function gets a
copy with a zero byte after it. A `bytearray` is passed in place, so it
is an output buffer. `None` is a null pointer, and a ctypes pointer or
array works as before. The length is still the caller's to pass, in
bytes:

```python
data = "salom".encode()
text.count(data, len(data), ord("o"))      # 1
out = bytearray(64)
n = text.write_name(out, len(out))         # fills `out`
```

## Callbacks without user data {#c.callbacks}

A C callback without a user-data pointer (an audio callback, a Cocoa
method) reaches the program through the globals made for sharing, the
only globals that change. The rest of the program pushes samples and
stores the volume; neither side waits for the other.

```mete {.fragment}
let VOLUME := atomic.Atomic[f32].new(1.0)
let SAMPLES := atomic.Ring[f32, 4096].new()

extern fn on_audio(out: *f32, frames: u32) {
	let v := VOLUME.load()
	for i in 0..frames as i64 {
		out.offset(i).* = (SAMPLES.pop() else 0.0) * v
	}
}
```

### A panic in a callback {#c.callbacks.panic}

A callback that panics while C is calling it unwinds like any other
panic: the frames of the C function are passed, and the Mete function
that called into C runs its `defer`s and drops what it owns before the
panic goes on to the task's end or to a `task.catch`.

This holds for a C function that is handed the callback in the call: one
with a parameter of a function type (`extern fn(...)`, `fn(...)`, or
either one nullable). Such a call is compiled as a call that may panic.
A call of any other C function is not: when C keeps a function from an
earlier call, or is given it as `*any`, and calls it later from a
function with no such parameter, the panic still passes, but the Mete
frame that made that call is left without its `defer`s and drops.

The C frames themselves are left as they are: what C code would have
done after the callback returned (freeing a buffer, unlocking) does not
happen.

```mete
const task := @import("std").task

extern fn qsort(base: *any, n: usize, size: usize, cmp: extern fn(*any, *any) -> i32)

extern fn cmp_positive(a: *any, b: *any) -> i32 {
	let x := (a as *i64).*
	let y := (b as *i64).*
	if x < 0 or y < 0 {
		panic("a negative number")
	}
	if x < y { -1 } else if x > y { 1 } else { 0 }
}

fn smallest(first: i64) -> i64 {
	defer print("defer in smallest")
	let mut data := [first, 7, 3, 9]
	qsort(&data[0], 4, 8, cmp_positive)
	data[0]
}

fn main() {
	// The `defer` runs although the panic came through `qsort`.
	let r := task.catch(fn() -> i64 { smallest(-5) })
	print(r else |msg| -1)                  // -1
}
```

## C in mete.toml {#c.manifest}

The `[c]` table of `mete.toml` builds C with the project:

```toml
[c]
include = ["vendor/include"]          # header search paths
sources = ["vendor/miniz.c",          # C files compiled with the project;
	{ path = "glfw.c", flags = ["-x", "objective-c"] }]  # one with its own flags
link    = ["m", "sqlite3"]            # system libraries (-lm -lsqlite3)
lib_dirs = ["/opt/homebrew/lib"]      # where `link` libraries are (-L)
flags   = ["-O2", "-DNDEBUG"]
```

A C file is compiled once. Its object is kept in the compiler's cache
(`~/Library/Caches/mete` on macOS, `~/.cache/mete` elsewhere) and used
again while the file, its headers, its flags and the compiler are the
same. `METE_CACHE=off` compiles every time. A package's `flags` are for
its own files.

With `--target` these C files are compiled for the target too.

### C without clang {#c.manifest.cc}

The `.c` files of `sources` are compiled by the compiler's own C compiler
([cc](#cc)): no other has to be installed.

In `--release` their functions join the program, where C and Mete inline
into each other, and a multiplication and an addition may become one
fused step in C as in Mete. In `--dev` each file is an object of its own,
kept as above, so a change of the Mete code builds no C; it goes through
the optimizer when the package's `flags` have an `-O`.

It compiles C11 and most of GNU's C: every expression on integer and
floating types, pointers and arrays (`&`, `*`, `[]`, pointer steps and
differences, string literals, `sizeof`, `_Generic`); structs and unions
laid out as clang lays them, bit-fields, initializers of every shape
(nested, designated, partial, a string into a `char` array) and
compound literals; global variables and `static` locals, their data
constant, with the addresses of other globals in it (a global that is
not `static` is a symbol other C files of the program reach through
`extern`); every statement (`if`, `switch` with fall-through and
GNU's `case a ... b`, `while`, `do`, `for`, `break`, `continue`,
`goto`, `return`) and calls, `setjmp` / `longjmp` among them; calls
by the target's C convention both ways with code clang compiled:
function pointers (tables of them in data too), structs and unions
passed and returned by value, variadic functions called (`printf`)
and defined (`va_start`, `va_arg`, `va_copy`, `va_end`, a `va_list`
passed on to `vprintf`), functions with no prototype.
`volatile`, `_Atomic`, `_Thread_local`, `asm`, `alloca` and
variable-length arrays, `long double`, `__int128` and GNU's extensions
(statement expressions, `typeof`, computed `goto`, `a ?: b`, vector
types: `vector_size`) compile too, and the headers of vector functions:
`<arm_neon.h>`, `<arm_acle.h>`, `<xmmintrin.h>` to `<nmmintrin.h>`
(MMX, SSE to SSE4.2), `<wmmintrin.h>`, `<cpuid.h>`. Complex numbers
(`_Complex`, `<complex.h>`) compile as well, and half
precision (`_Float16`, `__fp16`, `<arm_fp16.h>`). AVX and calls of blocks
do not yet: a file that needs them is an error.
Of `flags`, `-D`, `-U`, `-I` and `-O` apply and the others of a package
say nothing to it. A file whose own entry has a flag it does not know
(`{ path = ..., flags = ["-x", "objective-c"] }`) is compiled by `clang`, or
by the compiler `METE_CC` names, for this machine only.

### Checking C while it runs {#c.manifest.sanitize}

C has no checks, in any mode. `--sanitize` of `mete build`, `mete run`
and `mete test` adds them to every `.c` file it compiles in the
program, its packages' too, as clang's UndefinedBehaviorSanitizer:

- signed overflow of `+`, `-`, `*`, `/`, `%`, `++`, `--` and unary `-`
  (`__int128` and `_Atomic` objects aside), and division by zero;
- a null pointer read or stored through (`*p`, `p->m`, `p[i]`);
- a shift by a negative count or by the type's width and more;
- an index outside an array whose length its type says. The array that
  ends a structure reached through a pointer may go on past its length
  (`struct { int n; char text[1]; }` allocated longer): it is not
  checked.

A mistake ends the program with exit code 101 and the report of a panic:

```text
panic: index out of bounds: the array has 4 items
  at table.c:40:23
```

It is not a panic `task.catch` or `join` takes: nothing unwinds and no
`defer` runs, for the C frames in between cannot. The profile's `panic`
mode (`abort`, a handler) applies.

C that clang compiles is not checked: a file with flags of its own is
named in a warning (W0011), and a program whose C is all clang's is an
error. The memory
a pointer leads to is not checked either (a freed block, an item past a
`malloc`): that is AddressSanitizer's work.

A package (a dependency, `vendor/<name>`) may have a `[c]` table too. Its
paths are relative to the package, its `@cImport`s look in its own
`include` first, and its libraries, C files and flags join the build of
every program that imports it, so the program writes no `[c]` for it.

### The C library on Linux {#c.manifest.libc}

A Linux program links no C library unless it needs one: it is one static file, with no interpreter and no
`NEEDED` library, and the runtime is its start, its threads, its memory
and the rest it took from C before. The C library (glibc, linked
dynamically) comes in by itself when

- the project builds or links C (`[c] sources`, `[c] link`, a package's
  `[c]`);
- the program calls a C function nothing in it defines: an `extern fn`
  or a `@cImport` of its own (`getenv`, `qsort`), or a part of std that
  loads libraries at run time (`std.gpu`'s Vulkan, through `dlopen`).

`[build] libc` chooses instead:

```toml
[build]
libc = "auto"      # the default: as above
# libc = "none"    # never: a program that needs C does not build
# libc = "system"  # always the C library
```

`METE_NO_LIBC` (`1` none, `0` the system's, `auto`) is read before it.
glibc is never linked statically: its name lookups, `dlopen` and
character sets need its shared files. macOS programs always use
libSystem, and WebAssembly has none.

### C for Linux from another system {#c.manifest.linux}

A program for Linux can be built anywhere
([targets](../howto/targets.md#howto-targets.linux)), its C only on Linux:
`[c] sources`, a library in `[c] link` and `@cImport` are an error on another
machine. An `extern fn` of the C library's needs none of them.

### C on Windows {#c.manifest.windows}

A program for Windows (`--target x86_64-windows-gnu`) with `[c] sources`
is built on every machine with nothing installed: Mete's own C compiler
compiles them, with the headers of MinGW-w64 that ship with
Mete (the C library's, `windows.h` and its family, OpenGL, Direct3D 11).
Other C compilers have no part in it: a file with flags only clang knows,
and Objective-C and C++, are errors.

The C library is Windows' own, `ucrtbase.dll` (Windows 10 and later).
What it lacks (`printf` by that name, `long double` of 80 bits, `dirent.h`,
`getopt`, `gettimeofday` and other names of POSIX) is added to the
program. A program that calls no C links no C library.

A name of `[c] link` is looked for

- in the project's `lib_dirs`: `libNAME.a`, `NAME.lib`, `NAME.dll`,
  `libNAME.dll`;
- then among the DLLs of Windows, by their names (`user32`, `opengl32`),
  with nothing in `lib_dirs`.

`m`, `c`, `kernel32`, `user32`, `advapi32` and `shell32` are always there. Any
other name is an error.

As on Windows, `long` is 32 bits (`c.long` is `i32`), `wchar_t` 16, and C's
`stdout` writes `\r\n` for `\n` unless the program asks for binary mode
(`_setmode`); Mete's `print` does not.

### Per OS {#c.manifest.os}

`[c.<os>]` tables add to `[c]` for the build's target (the host, the
profile's `target`, or `--target`). They apply in this order: first
`[c]`, then the families the OS is in (`unix`, then `bsd`; or
`windows`), then the OS's own table. Each has the keys of `[c]`, and its
lists are appended in that order. `frameworks` (macOS's `-framework X`)
is written only in `[c.macos]`. Packages' manifests have these tables
too.

```toml
[c]                                   # every OS
link = ["raylib"]

[c.unix]                              # macOS, Linux, the BSDs
link = ["pthread"]
[c.bsd]                               # FreeBSD, OpenBSD, NetBSD
[c.windows]
link = ["winmm", "gdi32"]

[c.macos]                             # one OS, by the target's name:
frameworks = ["Cocoa", "IOKit"]       # macos, linux, windows, freebsd,
[c.linux]                             # openbsd, netbsd
link = ["GL", "X11", "dl"]
```

### Another version of a vendor library {#c.manifest.vendor}

`[vendor.<name>]` in a project's `mete.toml` uses another version of a
bundled vendor library.

```toml
[vendor.raylib]
version = "5.5"                       # what the headers must say
path = "/opt/raylib-5.5"              # its include/ and lib/; or:
# system = true                       # the installed one
out = "vendor/raylib/5.5"             # where its bindings go (default)
targets = ["aarch64-macos"]           # default: the build's target
```

The first build makes that version's bindings, with the bundled
package's `[bindings]` rules, into the project (`out`,
`vendor/<name>/<version>` by default; commit it like any source). Later
builds only check the hash, and make them again when the headers, the
rules or `mete bind` itself change. `@import("vendor/raylib")` then means that
package, so a function this version lacks is an error at the call.

The headers' version macro must say `version`. A build for a target not
in `targets` is an error. When the bundled package compiles the
library's sources (sqlite), the other copy is linked as
`[bindings] system_link` instead.

## Bindings packages {#c.bindings}

`[bindings]` makes a package from a C library's headers, once, with
`mete bind <package folder>`.

```toml
[bindings]
headers = ["sqlite3.h"]               # found in -I folders, then [c] include
define = { SQLITE_OMIT_X = "1" }      # -D for the headers
targets = ["aarch64-macos", "x86_64-linux-gnu", "x86_64-windows-gnu"]
version_macro = "SQLITE_VERSION"      # its value in the generated header
docs = "CAPI3REF:"                    # doc line: the title after this marker
                                      # (default: the `//` comment on the line)
extra = ["extra.mete"]                # hand-written Mete merged into lib.mete
skip = ["sqlite3_v*"]                 # functions not wrapped (`*` globs)
system_link = ["sqlite3"]             # a package with the library's sources:
                                      # what another copy is linked as

[bindings.names]
strip_prefix = { fn = "sqlite3_", const = "SQLITE_", type = "sqlite3_" }
type_case = "pascal"                  # sqlite3_index_info -> IndexInfo
rename = { sqlite3 = "Db" }

[bindings.types]                      # a C typedef written as this type
sqlite3_int64 = "i64"

[bindings.text]
owned_results = ["sqlite3_expanded_sql"]   # text results the caller frees
nullable = ["sqlite3_open_v2.zVfs"]        # `const char *` that may be NULL
results = ["const unsigned char *"]        # more results copied into `str`
copies = { destructor = "sqlite3_destructor_type", pass = "SQLITE_TRANSIENT" }

[bindings.enums]
members = "i32"                       # "i32", "u32" or "c" (C's type)
unsigned = ["ConfigFlags"]            # enums whose members stay `u32`

[bindings.params]                     # names of unnamed parameters
"sqlite3_bind_*" = ["stmt", "index", "value", "n", "encoding"]
```

`mete bind` writes:

| File | Holds |
|---|---|
| `c_<os>_<arch>.mete` | per target: what `@cImport` would give, the raw declarations. `@import("c.mete")` picks the build's target. |
| `lib.mete` | one for every target: `pub const c := @import("c.mete")`, the types under the package's names, enum members, constants, the `extra` files, and a wrapper per function |

A wrapper takes a `const char *` as `str` (`?str` when it is in
`nullable`), copies a text result into a `str` unless it is in
`owned_results`, and drops a destructor parameter that follows a string,
passing `copies.pass` (the library copies the text, which lives only
while the call runs).

`lib.mete` wraps only what every target has, the same way: a function
whose types differ between targets (a `char` parameter, a `long`) is
left to `c`. What is not wrapped is listed at the end of `lib.mete` with
the reason.

A generated file starts with `// GENERATED by mete bind, hash <h>`. An unchanged hash means nothing to do, and a file without that
line is never overwritten.

The raw modules say which targets the package has. Importing it in a
build with no operating system (profile `bare`), or for a target it has
no `c_<os>_<arch>.mete` for, is an error at the import.

## Edge cases {#c.edges}

```mete
const c := @cImport("stdlib.h", "string.h")

extern struct Pair { a: i32, b: i32 }

extern fn by_value(x: *any, y: *any) -> i32 {           // Mete's function for C's `qsort`
	let l := (x as *i32).*
	let r := (y as *i32).*
	if l < r { -1 } else if l > r { 1 } else { 0 }
}

fn main() {
	let mut xs: [3]i32 = [3, 1, 2]
	c.qsort(&xs[0], 3, @sizeOf(i32) as usize, by_value)
	print(xs)                                   // [1, 2, 3]
	print(c.strlen("salom".c_str()))            // 5
	print(c.getenv("NO_SUCH_NAME".c_str()) == none)     // true
	print(@sizeOf(Pair))                        // 8
	let p := Pair{a: 1, b: 2}
	print((&p).b)                               // 2
}
```

- `c_str()` copies; the copy lives to the end of the block. A pointer C
  keeps for later needs memory of its own (`mem.alloc`, or C's).
- A text with a zero byte inside ends there for C.
- Mete does not see what C does with a pointer: a wrong length there is a
  crash with no panic. `mete build --sanitize` checks the project's C.
- C's `long` is 64 bits on macOS and Linux and 32 on Windows: use the
  header's own types through `@cImport`.

## Not here {#c.not}

| Looked for | In Mete |
|---|---|
| C++ classes, templates | C functions around them (`extern "C"`) in a file of `[c] sources` |
| macros that take arguments | a small Mete function |
| a `str` or a list as a C parameter | a pointer and a length: `&xs[0]` and `len(xs)` |
| calling a Mete closure from C | an `extern fn` and a `*any` for its data |
