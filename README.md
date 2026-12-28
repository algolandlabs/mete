# Mete

A statically typed, compiled programming language: ownership without
lifetimes or a garbage collector, and compile-time code instead of macros.
The compiler is written in Mete.

This is a beta of version 1.0.0: the language and the library may still change. The
compiler builds programs for macOS, Linux and Windows, itself among them, and for iOS
and Android. The programs for Windows were not tried on a real Windows yet.

## Installing

A release has an archive for each system: macOS and Linux on arm64 and x86-64,
Windows on x86-64. It is one folder with everything in it, `bin/mete`, `lib` and
`docs`, and works wherever it is unpacked; no other compiler or linker is needed.

    scripts/install.sh FOLDER     # the folder with the archives and SHA256SUMS

puts it into `~/.mete` and says what to add to the `PATH`. On Windows, unpack the
`.zip` and put its `bin` in the `PATH`.

## Building

A `mete` that is already installed builds the compiler:

    mete build --release compiler/main.mete -o build/mete

Then:

    build/mete new hello          # a project
    build/mete run FILE           # builds and starts a program
    build/mete build --release    # a program to keep
    build/mete check              # only what is wrong
    build/mete test               # the tests of a project
    build/mete doc str.split      # the documentation of a name
    build/mete fmt                # its files laid out in the one way
    build/mete --help             # all of the commands

It looks for the standard library in `lib/std`, or where `METE_STD_DIR` says.

To be sure that the compiler comes from this source, with the archive of the earlier
compiler in FOLDER:

    scripts/bootstrap.sh FOLDER

It begins with one binary, an earlier compiler that `bootstrap.toml` names with its
SHA-256. That one builds the source here, the result builds it again, and so does
that one: the last two have the same bytes, or the script says that something is
wrong.

The archives of a release, for all the systems, made on one:

    build/mete run --release scripts/release.mete -- OUT

## Layout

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

## Licence

Apache License 2.0 with the LLVM Exceptions (`LICENSE`): a program you build with Mete
is yours, and need not name Mete for the parts of the library in it.

What others wrote, and its licences: `THIRD-PARTY.md`. A program that has some of those
parts in it gives their notices along; the table there says which.
