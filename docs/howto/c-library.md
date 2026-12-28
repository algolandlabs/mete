# Use a C library {#howto-c-library}

`mete.toml` says what to compile and link:

```toml
[c]
sources = ["add.c"]             # C files of yours
include = ["."]
link = ["sqlite3"]              # a library the system has
```

```mete {.skip}
const c := @cImport("add.h")

fn main() {
	print(c.add(2, 40))                         // 42
}
```

`@cImport` reads the header: its functions, structs, constants. Functions
of the C library itself need no `mete.toml`:

```mete
extern fn abs(n: i32) -> i32

fn main() {
	print(abs(-5))                              // 5
}
```

Texts for C end with a zero byte, and memory C gives has to be given back
to C: read [strings](#c.strings) and [memory](#c.memory) before the first
real library. More: [C interop](#c).
