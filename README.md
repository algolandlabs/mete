# Mete

A statically typed, compiled programming language: ownership without
lifetimes or a garbage collector, and compile-time code instead of macros.
The compiler is written in Mete.

Version 1.0.0 is in development: the compiler parses source files and does
not check or build programs yet.

## Building

A `mete` that is already installed builds the compiler:

    mete build --release compiler/main.mete -o build/mete
    build/mete dump tokens FILE
    build/mete dump ast FILE

## Layout

| Path | What it is |
|------|------------|
| `compiler/` | the compiler |
| `compiler/diag/` | errors and warnings: their codes and how they are drawn |
| `compiler/syntax/` | source text to tokens and to the syntax tree |
