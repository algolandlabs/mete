<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="branding/logo/mark-on-dark.svg">
    <img src="branding/logo/mark-on-light.svg" alt="Mete" width="120">
  </picture>
</p>

<h1 align="center">mete</h1>

<p align="center">
A statically typed, compiled programming language:<br>
ownership without lifetimes or a garbage collector, compile-time code instead of macros.
</p>

<p align="center">
<a href="#install">Install</a> ·
<a href="#a-first-look">A first look</a> ·
<a href="#proofs">Proofs</a> ·
<a href="docs/guide.md">The language on one page</a> ·
<a href="docs/tutorial">Tutorial</a> ·
<a href="docs/lang/std">Standard library</a>
</p>

```mete
const http := @import("std").http

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/hello/:name", fn(req: http.Request) -> http.Response {
		let name := req.param("name") else "world"
		http.Response.text("Hello, {name}!\n")
	})
	try http.serve("127.0.0.1:8080", app)
}
```

```text
$ mete run server.mete
$ curl http://127.0.0.1:8080/hello/Ali
Hello, Ali!
```

> **This is a beta** (1.0.0-beta.1). The language and the library may still change;
> [what to know before you use it](#status) is below.

## Why Mete

- **Memory is safe without a garbage collector.** Each value has one owner and is freed
  when the owner ends. The compiler finds use after a move and views that outlive what they
  look at, and you never write a lifetime. Raw pointers are there for those who need
  them; `mete audit` lists where a program uses them.
- **Mistakes are part of the types.** There is no `null` and there are no exceptions: `?T` may
  be nothing, `E!T` may be an error, and neither can be forgotten.
- **Checked when it runs, too.** An index out of range or an overflow stops the program
  in `--release` as well. A check that is proven needless costs nothing: it is left out.
- **Proven, not only tested.** Say what a function needs and promises, and `mete prove`
  shows that it holds for every input, or names the values that break it. The solver is built
  in. [An example](#proofs).
- **One tool, and nothing else to install.** The compiler, linker, C compiler, tests,
  formatter, documentation, language server and packages are one program. No LLVM, no Xcode,
  no Visual Studio.
- **Quick to build, small to ship.** On an Apple M2 Pro "Hello, world!" builds in 0.14 s, and its
  release build is one file of about 100 KB.
- **Builds for other systems from yours.** Linux, Windows, WebAssembly, iOS and Android,
  with one option and no other toolchain.
- **A large standard library.** HTTP/1.1, 2 and 3, TLS, JSON, regular expressions, tasks and channels,
  arrays with `@grad`, GPU, windows, images, sound, PDF, terminal interfaces.
- **Written in itself.** The compiler is Mete code and builds itself, the same bytes each time.

## Install

**macOS and Linux** (arm64, x86-64):

```sh
curl -fsSL https://raw.githubusercontent.com/algolandlabs/mete/main/scripts/install.sh | sh
```

**Windows** (10 and later, x86-64), in PowerShell:

```powershell
irm https://raw.githubusercontent.com/algolandlabs/mete/main/scripts/install.ps1 | iex
```

The script gets the archive for your system from the
[releases](https://github.com/algolandlabs/mete/releases), checks its SHA-256, puts it into
`~/.mete` and that into your `PATH`: open a new terminal, and `mete` is there. By hand it is the same: unpack an archive anywhere and put its `bin` in the
`PATH`. To take Mete away, remove `~/.mete` and its line in your shell's file.

```text
$ mete new hello
$ cd hello
$ mete run
Hello, world!
```

## A first look

**Ownership.** How a function takes a value is in its signature: it reads it, changes it
(`mut`), or takes it (`own`).

```mete
struct User {
	name: str
	tags: [..]str
}

// Reads: nothing is copied, and the caller keeps it.
fn describe(u: User) -> str { "{u.name}: {u.tags.join(", ")}" }

// Changes the caller's value.
fn tag(u: mut User, t: str) { u.tags.append(t) }

// Takes it: the caller has it no more.
fn archive(u: own User) -> i64 { len(u.tags) }

fn main() {
	let mut u := User{name: "Ali", tags: [..]["admin"]}
	tag(u, "beta")
	print(describe(u))       // Ali: admin, beta
	print(archive(u))        // 2
	// print(u.name)         // error: `u` was moved
}
```

**Errors.** `else` gives another value, `try` passes the error up, `match` looks at each.

```mete
error AgeError {
	NotANumber
	TooYoung(age: i64)
}

fn age(text: str) -> AgeError!i64 {
	let n := text.parse_int() else return AgeError.NotANumber
	if n < 18 { return AgeError.TooYoung(n) }
	n
}

fn main() {
	print(age("30") else 0)              // 30
	match age("12") {
		ok(n) => print("welcome, {n}")
		NotANumber => print("a number, please")
		TooYoung(n) => print("{18 - n} more years")    // 6 more years
	}
}
```

**Tasks.** Any function runs beside the others; channels carry values between them.

```mete
const task := @import("std").task

fn main() {
	let results := task.Channel[i64].new(capacity: 4)
	for n in 1..5 {
		task.spawn(fn() { results.send(n * n) })
	}
	let mut sum := 0
	for _ in 1..5 {
		sum += results.recv() else 0
	}
	print(sum)       // 30
}
```

## Proofs

A test tries some inputs; a proof is for all of them. This function finds the middle of a range, as
binary search does. It works for every number a test is likely to try:

```mete
fn middle(lo: i64, hi: i64) -> i64 {
	@requires(0 <= lo and lo <= hi)
	@ensures(lo <= @result and @result <= hi)
	(lo + hi) / 2
}

fn main() {
	print(middle(2, 6))    // 4
}
```

`mete prove` finds where it does not:

```text
$ mete prove middle.mete
fn middle
  middle.mete:4:2  overflow  `(lo + hi)`  refuted
    lo → 4611686018427387904
    hi → 4611686018427387904
    fails: `middle(4611686018427387904, 4611686018427387904)`
  middle.mete:4:2  contract  `@ensures(lo <= @result and @result <= hi)`  proven

2 conditions in 1 function: 1 proven, 1 refuted
```

With `lo + (hi - lo) / 2` in its place:

```text
3 conditions in 1 function: 3 proven
```

- **Contracts are part of the language**: `@requires`, `@ensures`, `@invariant` for loops and structs,
  `@forall` and `@sum` over items, lemmas proven by induction, `@decreases` for calls that end.
- **They are useful before any proof.** What is not proven is checked while the program runs, in
  `--release` too (`@forall` and `@sum` only in `--dev`; `--fast` checks no contracts).
- **Proofs make a program faster.** A `--release` build leaves out the checks that `mete prove` has
  proven, contracts and indexes alike.
- **Without contracts too:** `mete prove --all` looks at the overflows, indexes, divisions and shifts of
  every function, and `--suggest` writes the `@requires` that seems to be missing.
- **Its answers are checked.** A small separate checker goes over each step of the solver.

Not everything can be proven: a condition may come back `not proven`, with the reason, and then its
check stays. How the program becomes the solver's question is not itself checked by a proof.
More: [contracts and proofs](docs/lang/contracts.md).

## Learn more

[The guide](docs/guide.md) has the whole language on one page, and [the tutorial](docs/tutorial) goes step
by step. There is a page for those who come from [Python](docs/from/python.md), [TypeScript](docs/from/typescript.md),
[Go](docs/from/go.md), [Rust](docs/from/rust.md), [C](docs/from/c.md) or [Zig](docs/from/zig.md).

## The commands

| Command | Does |
|---|---|
| `mete new hello` | makes a project |
| `mete run` | builds and starts it; also one file: `mete run hello.mete` |
| `mete check` | only looks for mistakes |
| `mete test`, `mete bench` | runs its tests, measures its benchmarks |
| `mete build --release` | a fast program to keep |
| `mete build --target x86_64-unknown-linux-gnu` | the same for [another system](docs/howto/targets.md) |
| `mete fmt FILE` | lays a file out in the one way |
| `mete add` | adds a package from Git |
| `mete doc str.split`, `mete explain E0061` | the documentation of a name, of an error |
| `mete prove` | [proves](#proofs) that checks and contracts never fail |
| `mete audit` | looks for known weaknesses: secrets in the code, weak hashes, raw memory |
| `mete lsp` | the language server, for [Neovim, Helix, Emacs and others](docs/tools/editors.md) |

## Status

| | |
|---|---|
| macOS arm64 | what Mete is developed and tested on |
| macOS x86-64, Linux arm64 and x86-64 | supported, less tested |
| Windows x86-64 | builds; not tried on a real Windows yet |
| iOS, Android | programs build; new |

- The language and the library may change before 1.0.0.
- TLS and the cryptography are Mete's own and had no independent audit. Put a server that is
  open to the internet behind a proxy that ends TLS.
- Something is wrong? An [issue](https://github.com/algolandlabs/mete/issues) with a small program
  that shows it helps most.

## Building the compiler

An installed `mete` builds it:

```sh
mete build --release compiler/main.mete -o build/mete
```

It looks for the standard library in `lib/std`, or where `METE_STD_DIR` says. The archives of a
release, for all the systems, made on one:

```sh
build/mete run --release scripts/release.mete -- OUT
```

<details>
<summary>What is where</summary>

| Path | What it is |
|------|------------|
| `compiler/` | the compiler |
| `compiler/diag/` | errors and warnings: their codes and how they are drawn |
| `compiler/syntax/` | source text to tokens and to the syntax tree |
| `compiler/project/` | `mete.toml`, profiles and targets |
| `compiler/load/` | the modules a program is made of |
| `compiler/sema/` | the checker: what the names of a program stand for |
| `compiler/mir/` | checked code to blocks of simple statements |
| `compiler/grad/` | the functions of `@grad` |
| `compiler/proof/` | the proof that takes needless checks away |
| `compiler/emit/` | from blocks to the back end's program |
| `compiler/khan/` | khan, the back end: a program to machine code in an object file |
| `compiler/objfile/` | the formats of object files |
| `compiler/ld/` | the linker: object files to a program |
| `compiler/cc/` | the C compiler: the C files of a program to khan's text |
| `compiler/format/` | the layout of a file: `mete fmt` |
| `compiler/docs/` | the documentation: `mete doc`, `mete guide`, `mete explain` |
| `compiler/query/` | what an editor asks: the declarations and what each name refers to |
| `compiler/lsp/` | the language server: `mete lsp` |
| `compiler/cli/` | the commands and their options |
| `compiler/driver/` | the stages of a build one after another |
| `compiler/testing/` | tests: which ones, how they run, what is said of them |
| `lib/std/` | the standard library, and in `rt/` the runtime of every program |
| `lib/sys/` | what the libraries of each system give, for the linker; the C headers of Windows |
| `lib/vendor/` | packages around C libraries: raylib, SQLite |
| `docs/` | the documentation, which `mete doc` and `mete guide` show |
| `branding/` | the logo and the colours |
| `scripts/` | the bootstrap, a release, installing; `gen_*` make the tables of `lib/std` |

</details>

## Licence

Copyright 2026 Ali. [Apache License 2.0](LICENSE) with the LLVM Exceptions: a program you build with
Mete is yours, and need not name Mete for the parts of the library in it.

What others wrote, and its licences: [THIRD-PARTY.md](THIRD-PARTY.md). A program that has some of
those parts in it gives their notices along; the table there says which.
