# The commands of mete {#commands}

One program does everything: `mete COMMAND`. `mete COMMAND --help` prints
the flags in full. A `FILE` left out is the project of the current folder
(its `mete.toml`).

| You want | Command |
|---|---|
| to start | [`new`](#commands.new), [`run`](#commands.run) |
| an executable | [`build`](#build-test.build) |
| only the errors | [`check`](#commands.check), [`lint`](#commands.lint) |
| tests, times | [`test`](#build-test.test), [`bench`](#commands.bench) |
| the layout of the source | [`fmt`](#commands.fmt) |
| to read about something | [`guide`, `doc`, `explain`](#commands.doc) |
| somebody's package | [`add`, `remove`, `update`, `vendor`](#build-test.packages) |
| a program of yours in every folder | [`install`](#commands.install) |
| to show that a check cannot fail | [`prove`](#commands.prove) |
| an editor that knows Mete | [`lsp`](#commands.lsp) |
| what the compiler makes of a file | [`dump`](#commands.dump) |

## Exit statuses {#commands.exit}

| Status | Meaning |
|---|---|
| 0 | done; warnings do not change it |
| 1 | the source has an error, a test failed, nothing was found |
| 2 | the command line or `mete.toml` is wrong |
| the program's own | `mete run` gives on what the program ended with: 101 for a panic, 1 for an error out of `main` |

Results go to stdout, messages to stderr: `mete run a.mete > out.txt`
writes only what the program prints.

## new {#commands.new}

`mete new PATH` makes a folder with `mete.toml`, `main.mete` and `tests/`.
The last part of the path is the package's name: letters, digits and `_`.
A folder that is there already is an error.

## run {#commands.run}

`mete run [FILE] [-- ARGS]` builds the program and starts it. What stands
after `--` is the program's. The modes and targets are those of
[`build`](#build-test.build); `--bin NAME` picks one of several programs.
A program not changed since starts at once.

`mete run --report-alloc` prints the memory when the program ends: how many
allocations, the most at one time, what was not given back.

## check {#commands.check}

`mete check [FILE]` finds the errors and warnings and makes nothing. It
prints nothing when there are none. The bodies of `test` and `bench` blocks
are left out: `mete test` checks those.

- `--profile`, `--target`: as if built for it. Code for another system is
  checked without its machine.
- `--checks`: the [checks left](#build-test.checks) for the time the program
  runs, each with what is not known; `--json`: the same, an object a line.

## lint {#commands.lint}

`mete lint` is `check` with the project's lints. There is one:
`--deny lowlevel` (in `mete.toml`: `[lint] deny = ["lowlevel"]`) makes raw
pointers and the low-level `@` functions an error in the project's own files
([E0075](../errors/E0075.md)).

## bench {#commands.bench}

`mete bench [FILE]` runs the `bench "name" { }` blocks, always optimized, and
prints a line each: the time, the allocations and the bytes of one run
([benchmarks](#testing.bench)). `--filter TEXT` picks by name.

## fmt {#commands.fmt}

`mete fmt [PATHS]` writes the files anew in the one layout: tabs, spaces
around operators, the author's own line breaks. There are no options.

- Without a path it takes the **whole project**, in place. Name the files to
  touch only those.
- `--check` writes nothing, prints the files that are not in the layout and
  ends with 1 when there are any: for CI.
- `--stdin` reads a source and prints it laid out: for an editor.
- A file that does not parse is left as it is; the error is printed and the
  status is 1.

## guide, doc, explain {#commands.doc}

| Command | Prints |
|---|---|
| `mete guide` | the language on one page |
| `mete guide errors` | one section of it; `--list` names them |
| `mete doc std.fs` | a package: its page and its items |
| `mete doc std.fs.read_dir`, `str.split`, `dynarray.append` | one item: its signature, its comment |
| `mete doc '#errors.try'` | a section by its id; the `#` needs quotes in a shell |
| `mete doc` | the contents: the pages in the order of the book; `--list` has every name |
| `mete explain E0062` | a diagnostic: why, a wrong and a right form |
| `mete explain 'division by zero'` | a panic, by its message; an error's text works too |
| `mete guide NAME` | the guide of a package that the project uses by `path` |

A name that is not there gives the nearest ones and status 1. `--short` is
the first paragraph only, `--json` for programs, `--list NAME` the names that
begin so.

In a project `mete doc` knows the project's own items and its docs folder
(`[docs]`) as well. For those who write docs:

| Command | Does |
|---|---|
| `mete doc --check DIR` | ids written twice, links to nothing, pages missing in `book.toml`, or before what they [build on](#docs-first) |
| `mete doc --test PATHS` | runs each ```` ```mete ```` block and compares what its comments promise ([how](#docs-code)); `-j N`: how many at once |
| `mete doc --undocumented PATHS` | the `pub` items with no `///` |

## install, uninstall, clean {#commands.install}

- `mete install [DIR]` builds the project's programs with `--release` and
  puts them in `~/.mete/bin`; `--git URL [--tag T]` does it for a
  repository. Put that folder in your `PATH` once.
- `mete uninstall NAME` takes one away.
- `mete clean` removes the project's `build/`; `--packages` removes the
  fetched packages of this computer.

## upgrade {#commands.upgrade}

`mete upgrade` gets the newest Mete from the releases on GitHub and goes over
to it. The archive is checked against the release's SHA-256, unpacked in
`~/.mete/versions` and started once; only then does `mete` lead to it, so a
download that breaks off changes nothing.

| Command | Does |
|---|---|
| `mete upgrade` | goes over to the newest version; a final one takes no pre-release |
| `mete upgrade --check` | says whether there is a newer one, with status 1, and changes nothing |
| `mete upgrade 1.0.0-beta.2` | goes over to that version, also an earlier one |

Two versions stay, the new one and the one before: `mete upgrade` with its
number goes back without a download. Nothing looks for a new version unless
this command is called. A `mete` that is not in `~/.mete`, built from the source or
put there by a package manager, is not changed. `METE_URL` names another address
that the files of a release are at. (Packages of a project: `mete update`.)

## prove {#commands.prove}

`mete prove [FILE]` looks at the functions with
[contracts](#contracts) and lists every check in them (an index, an
overflow, a division, the contract): `ok` is proven, `fail` refuted, with the
values that break it below the list, and `open` not proven, with the reason.
`--quiet` leaves the list out, `--bin NAME` picks a program of the project.
`--all` takes every function,
`--suggest` looks for the `@requires` that is missing. `--timeout MS` limits the
time of each condition; without it the limit is a count of steps, so that the
answers are the same on every machine. `--smt` prints the questions as SMT-LIB
for another solver. The exit code is 1 when a condition is refuted. A `--release` build
with [`--proven`](#build-test.proven) leaves out what is proven. More:
[proving](#contracts.prove).

## lsp {#commands.lsp}

`mete lsp` is the language server: it speaks LSP on stdin and stdout, and an
editor starts it. It has diagnostics as one types, completion, hover, going
to a definition, references, renaming, and formatting. In an editor give
`mete lsp` as the command for files ending in `.mete` ([how](#editors)).

`mete query FILE` is what it asks the compiler: one JSON document with the
diagnostics.

| Option | Adds |
|---|---|
| `--index` | every declaration and what each name refers to, a list for each module |
| `--at LINE:CHARACTER` | the type of the expression that ends there |
| `--keys` | nothing is checked: only which modules have an index that is kept |
| `--stdin` | the file's text comes from stdin, as an editor has it unsaved |

Lines and characters are counted from 0, in units of UTF-16. The indexes are
kept in the compiler's cache, and the document names them;
`METE_CACHE=off` puts them into the document. A program with errors is an
answer too, with status 0.

## dump {#commands.dump}

`mete dump WHAT FILE` prints what a stage of the compiler made of a file:

| What | Is |
|---|---|
| `tokens`, `ast` | the text read |
| `manifest` | what a `mete.toml` says |
| `modules` | the files a program is made of, and what each imports |
| `names`, `types`, `consts` | what each module declares; fields, variants and signatures; the values of constants, globals and defaults |
| `bodies` | the checked functions |
| `lowered`, `prepared`, `proved`, `guarded`, `owned`, `freed`, `needed`, `mir` | the functions as blocks, after each step |
| `khan` | what the [back end](#khan) is given |
| `wgsl` | the shaders of its `@gpu fn`s |
| `values` | the variables and what is known of them |
| `checks` | nothing but what is wrong with it |
| `index` | where each name is declared |

It is for those who work on the compiler; its form changes.

## Others {#commands.others}

| Command | Does |
|---|---|
| `mete bind DIR` | writes the package of a C library from its headers ([bindings](#c.bindings)) |
| `mete pgo merge` | joins the profiles of several runs ([profile-guided builds](#build-test.pgo)) |

## Variables of the environment {#commands.env}

Flags do the daily work; these are for the rest.

| Variable | Does |
|---|---|
| `METE_CACHE=off` | keeps and uses nothing kept |
| `METE_CACHE_DIR` | where the cache is (`~/Library/Caches/mete`, `~/.cache/mete`) |
| `METE_HOME` | where packages and installed programs are (`~/.mete`) |
| `METE_TIMINGS=1` | the time of each stage |
| `METE_CC` | the compiler for Objective-C and for C with flags of its own (`clang`) |
| `METE_GPU=vulkan` | at a build on macOS: the GPU through Vulkan |
| `METE_LOG=debug` | the level of [`std.log`](#std-log) in a program |
| `NO_COLOR=1` | no colours |
