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

On macOS and Linux:

```text
$ curl -fsSL https://raw.githubusercontent.com/algolandlabs/mete/main/scripts/install.sh | sh
```

On Windows, in PowerShell:

```text
> irm https://raw.githubusercontent.com/algolandlabs/mete/main/scripts/install.ps1 | iex
```

The script gets the archive from the releases on GitHub, looks that it is
whole, puts it into `~/.mete` and that into your `PATH`: open a new terminal,
and `mete` is there. `METE_VERSION` names another version.

This is done once: from then on [`mete upgrade`](#commands.upgrade) gets the
newest version, and goes back to an earlier one.

By hand it is the same: unpack an archive anywhere and put its `bin` in the
`PATH`. `scripts/install.sh FOLDER` takes the archive and `SHA256SUMS` from a
folder.

## From the source {#install.source}

```text
$ scripts/bootstrap.sh
```

begins with an earlier release, which it gets from GitHub, builds the source
with it, and builds it again with the result until two builds have the same
bytes: `build/mete`. `scripts/bootstrap.sh FOLDER` takes the archive of that
release from a folder.

## Did it work? {#install.check}

```text
$ mete --version
$ mete --help
```

| What you see | What it is |
|---|---|
| `command not found: mete` | the folder `bin` is not in the `PATH` of this shell: open a new one, or add the line |
| the library is not found | the folder `lib` has to stay beside `bin`; `METE_STD_DIR` names another place for the library |

To take Mete away, remove `~/.mete`, and its line in the file your shell reads
(`~/.zshrc`, `~/.bashrc`), which the script named.

Next: [your first program](#first).
