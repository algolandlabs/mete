# Installing Mete {#install}

Mete is one folder: the compiler, the standard library and these pages. It
needs no other compiler, no linker and no SDK.

## From an archive {#install.archive}

There is an archive for each system:

| System | Processor |
|---|---|
| macOS | arm64, x86-64 |
| Linux | arm64, x86-64 |
| Windows | x86-64 |

On macOS and Linux, with the archives and their `SHA256SUMS` in a folder:

```text
$ scripts/install.sh FOLDER
```

It looks that the archive is whole, puts it into `~/.mete`, and says which
line your shell needs for the `PATH`. By hand it is the same: unpack the
archive anywhere and put its `bin` in the `PATH`. On Windows, unpack the
`.zip` and do that.

## From the source {#install.source}

```text
$ scripts/bootstrap.sh FOLDER
```

begins with one earlier compiler, whose archive is in FOLDER, builds the source with it, and builds it
again with the result until two builds have the same bytes.

## Did it work? {#install.check}

```text
$ mete --version
$ mete --help
```

| What you see | What it is |
|---|---|
| `command not found: mete` | the folder `bin` is not in the `PATH` of this shell: open a new one, or add the line |
| the library is not found | the folder `lib` has to stay beside `bin`; `METE_STD_DIR` names another place for the library |

To take Mete away, remove `~/.mete`.

Next: [your first program](#first).
