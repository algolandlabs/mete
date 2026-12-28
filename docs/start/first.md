# Your first program {#first}

Write this into a file `hello.mete`:

```mete
fn main() {
	print("Hello, world!")                      // Hello, world!
}
```

and start it:

```text
$ mete run hello.mete
Hello, world!
```

`fn main()` is where a program begins, and `print` writes a value and a new
line. `mete run` compiles the file to machine code and starts it.

## A smaller one {#first.script}

For a few lines, `main` may be left out. The file is a script, and runs from
top to bottom:

```mete
let name := "Ali"
print("Hello, {name}!")                         // Hello, Ali!
print(6 * 7)                                    // 42
```

`{name}` inside the quotes puts the value there.

## When it is wrong {#first.wrong}

Mistakes are found before the program starts:

```mete
fn main() {
	let count := 3
	// count = 4  // ERROR: count does not change
	print(count)                                // 3
}
```

The message shows the line, says why, and most often what to write instead.
Each has a code such as `E0032`, and `mete explain E0032` tells more about it,
with a wrong and a right example.

## The commands you need first {#first.commands}

| Command | Does |
|---|---|
| `mete run hello.mete` | builds and starts it |
| `mete check hello.mete` | only looks for mistakes, which is quicker |
| `mete build --release hello.mete -o hello` | a fast program to keep: one file, `./hello` |
| `mete fmt hello.mete` | lays the file out in the one way |
| `mete doc str.split` | the documentation of a name |

More than one file, tests, libraries: [start a project](#howto-project).

## Where to go from here {#first.next}

| You | Read |
|---|---|
| are new to Mete, or to programming in a compiled language | [the tutorial](#tutorial), from its first page |
| know several languages and want the rules at once | [the guide](#guide), one page |
| come from one language | [Python](#from-python), [TypeScript](#from-typescript), [Go](#from-go), [Rust](#from-rust), [C](#from-c), [Zig](#from-zig) |
| have one task to do | the how-to pages: [files](#howto-files), [the command line](#howto-cli), [JSON](#howto-data), [an HTTP server](#howto-http-server) |
