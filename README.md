# Mete

A statically typed, compiled programming language: ownership without
lifetimes or a garbage collector, and compile-time code instead of macros.
The compiler is written in Mete.

Version 1.0.0 is in development: the compiler builds programs for macOS, Linux and
Windows, itself among them.

## Building

A `mete` that is already installed builds the compiler:

    mete build --release compiler/main.mete -o build/mete
    build/mete build --release FILE -o OUT
    build/mete dump tokens FILE
    build/mete dump ast FILE
    build/mete dump manifest FILE
    build/mete dump modules FILE
    build/mete dump names FILE
    build/mete dump types FILE
    build/mete dump consts FILE
    build/mete dump bodies FILE
    build/mete dump lowered FILE
    build/mete dump mir FILE
    build/mete dump khan FILE

It looks for the standard library in `lib/std`, or where `METE_STD_DIR` says.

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
| `compiler/driver/` | the commands: the stages one after another |
