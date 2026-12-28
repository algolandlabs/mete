# The linker {#ld}

`mete build` links by itself: Mach-O for macOS, ELF for Linux, PE for
Windows, WebAssembly. No SDK, Xcode or linker has to be installed: the names
that the system's libraries give come with the compiler as lists
(`lib/sys`), so a program for one system can be linked on another.

- A name nobody defines is an error that says which object asks for it. It is
  almost always a C file missing in `[c] sources` or a library in `[c] link`
  ([E0026](../errors/E0026.md)).
- Libraries of `[c] link` are looked for in `[c] lib_dirs`, then where the
  system has them ([C in mete.toml](#c.manifest)).
- `mete build --lib` makes a shared library, a static one and a C header.
- What no code reaches is left out of a program.
- On macOS a program is signed ad hoc, as the system asks of every program.

The same objects give the same bytes.
