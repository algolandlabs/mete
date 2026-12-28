# The C compiler {#cc}

The `.c` files of a project's `[c] sources` are compiled by the C compiler
inside `mete`: a project with C needs no other. Which C it takes is in
[C without clang](#c.manifest.cc).

- It runs in `mete build`; there is no command of its own.
- `-D`, `-U`, `-I` and `-O` of `[c] flags` apply.
- In `--release` the C joins the program: C and Mete inline into each other.
- [`--sanitize`](#c.manifest.sanitize) checks it while it runs.
- A mistake in the C is shown as one in Mete is, with its line and a mark.

What it does not take, on macOS, is Objective-C and a file with flags of its
own that it does not know: `clang` compiles those, or the compiler that
`METE_CC` names.
