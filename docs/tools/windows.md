# Mete on Windows {#windows}

The compiler for Windows (10 and later, x86-64) is a folder in a `.zip`:
nothing is installed, and no other compiler, linker or library is needed.
A program for Windows can be built on macOS and Linux too
(`mete build --target x86_64-windows-gnu`), with the same result.

## The folder {#windows.folder}

`mete-VERSION-x86_64-windows.zip` is unpacked anywhere; its `bin` is put in
`PATH`.

| In it | What it is |
|---|---|
| `bin\mete.exe` | the compiler, with the linker, the C compiler and the rest inside |
| `lib\` | the standard library and the vendor packages |
| `docs\` | what `mete doc`, `mete guide` and `mete explain` show |

The compiler finds the other two beside `bin`. `METE_STD_DIR` and
`METE_VENDOR_DIR` name other folders for the library. A `mete` with
`lib/std` beside it does the same on macOS and Linux.

What it keeps between builds is in `%LOCALAPPDATA%\mete` (`METE_CACHE_DIR`
names another folder); the packages it downloads, with `git` from `PATH`,
in `%USERPROFILE%\.mete` (`METE_HOME`).

## What is not there {#windows.without}

- A library (`mete build --lib`) cannot be built for Windows yet.
- AVX in C, C++ and Objective-C are errors.

`@cImport`, `mete bind` and the C of a project (`[c] sources`) work with
nothing installed ([C on Windows](#c.manifest.windows)).
