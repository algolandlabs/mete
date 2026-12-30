# Building and testing a project {#build-test}

A project is built and tested with `mete` alone: no shell script, no case
runner of its own. This page is the spec of `mete build` and
`mete test` in a project. What is still to be decided is marked **Open**.

The sample project `tests/projects/build_test/` shows every rule.

## A project {#build-test.project}

A project is a folder with a `mete.toml`. Its parts:

| Part | Written as | Built / run by |
|---|---|---|
| a library | `lib.mete` (the package's root) | checked by `mete build` when the folder has no program, used by programs |
| programs | `[[bin]]` tables, or `[package] entry` for one | `mete build`, `mete run` |
| unit tests | `test "…" { }` blocks in any module | `mete test` |
| case tests | files in the folders of `[test.cases]` | `mete test` |
| test programs | `[[test.programs]]` tables | `mete test` |

```toml
[package]
name = "tally"
version = "0.1.0"

[[bin]]
name = "tally"
entry = "src/main.mete"

[[bin]]
name = "tally-gen"
entry = "src/gen.mete"

[test]
timeout = "60s"            # a test's limit

[test.cases]
dirs = ["tests/cases"]     # case files and their expectations
program = "tally"          # the [[bin]] a case runs
extension = "txt"          # what a case file ends with
default = "{file}"         # its arguments when its first line names none
mode = "dev"               # the program's build for its cases (dev, release, fast)
tmp = "build/tests/tmp"    # where `{tmp}` folders are made (and removed)

[[test.programs]]
name = "api"               # a program built and run as a test
entry = "tests/api.mete"
```

## mete build {#build-test.build}

- `mete build` in a project builds every program (each `[[bin]]`) and
  checks the library, in one run: a line a program, one exit status. `--bin NAME` (repeatable) picks programs; `-o FILE` names the
  output and needs exactly one program.
- Programs go to `build/<profile>/<mode>/NAME` inside the project:
  `build/app/dev/tally`, `build/app/release/tally`;
  a program of another profile is built for it in the same run
  (`build/web/dev/…`). A new build of a
  program replaces the old one; nothing else is kept there.
- How it goes is said on the standard error, to a pipe or a file too: under
  each program a line for each part, `ok` or `fail`, with how much there was
  to do and its time, then how many programs were built, were `unchanged` or
  failed (a library is `checked`). `check` reads and checks the source, the standard library's too;
  `compile` makes machine code of the functions that the program can reach;
  `link` writes the file. After a part that failed comes why.
- On the standard output is only where each program of a project is, `NAME:
  FILE`, for scripts; on a terminal, where the lines have said it, it is left
  out. `--quiet` (`-q`) prints only what is wrong.

  ```text
  tally  release
      ok   check      129 files, 30277 lines                  105.0 ms
      ok   compile    1472 functions                           90.1 ms
      ok   link       build/app/release/tally, 101.3 KB        4.96 ms
  site  release, web
      ok   unchanged  build/web/release/site.wasm, 12.4 KB     0.04 ms

  1 built, 1 unchanged  in 206.3 ms
  ```
- `mete run` in a project of one program needs no name; with several it
  asks for `--bin` and lists them.
- `mete run` builds the program as `mete build` does and starts it; on
  macOS and Linux the `mete` process becomes the program, so a signal
  sent to it and its exit code are the program's.
- `mete clean` removes `build/` and the project's cache.
- A second build of an unchanged project does no code generation: a
  package whose sources, dependencies' interfaces, compiler, mode, profile
  and target are unchanged is taken from the cache. The cache keeps
  one version of each thing; a newer one replaces it.
  A build from the cache is byte for byte the build without it.

A build of which nothing changed does nothing: not the front
end, not the back end, not the link. Beside the program's cache folder
`mete build` keeps a record, `<program>.built`: every file the build read
with its content's hash, every place it looked at, the compiler, the
settings and the messages. While all of it holds, the program there is
the answer, and the build's warnings are shown again. A file whose size
and times are the recorded ones is not read again; one only touched is
compared by its content. `--stats` always builds.

- `mete run` keeps its program the same way: a project's in
  `build/cache/run/<profile>/<mode>/<program>/`, one program and its
  record; a file's outside a project in the compiler's cache folder, the
  8 run last. `METE_CACHE=off` keeps none.
- Built each time: a program for another target (WebAssembly
  too), a `mete build FILE` outside a project and a project with
  `[vendor.<name>]`.

Modes: `dev` (checks, probes, fast to build),
`release` (optimized, overflow and index checks kept), `fast` (optimized,
checks off). `--mode X`, or `--release` / `--fast`; plain `mete build`,
`mete run` and `mete test` are `dev`, `mete bench` is `release`.

### The cache {#build-test.cache}

Object code is kept, so an edit makes anew only what it touched. A build from
the cache is byte for byte the build without it: the key holds the target,
the mode, the settings and the compiler itself. A program keeps one version,
in `build/cache/<profile>/<mode>/<program>/`; `mete clean` empties it.

### The back end {#build-test.backend}

[khan](#khan), part of the compiler, makes the machine code of everything:
programs, their C files, `mete build --lib`, tests and WebAssembly.

| Target | Where from |
|---|---|
| macOS, Linux on x86-64 and 64-bit Arm, Windows on x86-64 | `--target`, or this machine |
| iOS and Android on 64-bit Arm | `--target` |
| `wasm32` | the profiles `wasi`, `wasip2` and `web` |

Programs without an OS (the profile `bare` with a `target`) are checked by
this version (`mete check`), and not built yet.

- C files: in `--dev` each is an object of its own; in `--release` they are
  part of the program, inlined into its Mete code and it into them. An `asm`
  instruction the assembler does not know is an error that names it.
- `METE_TIMINGS=1` and `--stats` show the time of its stages.

## Debugging {#build-test.debug}

A `--dev` program for macOS, Linux or Windows tells a debugger (lldb, gdb) its source: the lines, the functions,
the variables and their types. No flag asks for it, and a
`--release` program has none of it.

- On macOS it is beside the program, in `APP.dSYM`: a debugger finds it
  there by itself. A later build without debug information takes it away.
  On Linux and Windows it is in the program.
- `lldb APP`, then `b main.mete:12` or `b my_function`, `run`, `n`, `s`,
  `bt`, `p x`, `frame variable`. A step goes over the standard runtime's
  code, which has no lines.
- Every variable is shown in its whole scope, the last value it was given,
  also after the code's last use of it; of two of one name, the inner one.
- lldb on macOS shows values as Mete writes them (`"text"`, `len 2 [1, 2]`,
  `none`, `Box(w = 3, h = 4)`, `Bad.Worse`) by a script in `APP.dSYM`. It
  runs a program's script only when allowed to, once and for all by this
  line in `~/.lldbinit`:
  `settings set target.load-script-from-symbol-file true`. lldb then runs
  the script of every program you open in it, so a program you do not
  trust is opened with `lldb --no-lldbinit`.
- Without the script, and in gdb, they are shown as they are laid out: an
  optional is `{has, value}`, an error union `{error, value}`, an enum with
  data `{tag, data}`, a `[..]T` a pointer to its `{len, cap, data}`, and a
  `str`'s text goes on after its `len` bytes.
- The C of a package's `[c]` sources is stepped into as Mete is, its
  variables shown by C's names and types: `(shape) s = { at = (x = 13,
  y = 4) ... }`, `color = GREEN`, bit-fields, unions. Global variables are
  not told.
- For Windows it is DWARF too: gdb and lldb read it, Visual Studio and
  WinDbg do not.
- A file that clang compiles (Objective-C) has none.

## Profiling {#build-test.profile}

A sampling profiler (`sample` and Instruments on macOS, `perf` on Linux)
finds who called a function by the chain of frame records: each function
that has a frame points the frame pointer (`x29`, `rbp`) at its record.

- A `--dev` program always keeps the chain.
- A `--release` program keeps it with `mete build --release
  --frame-pointers`. Without the flag the frame pointer is not set (one
  instruction fewer a call on arm64, a register more on x86-64: up to 4 %
  of a program that does little but call), and a profiler shows each
  function right under its thread, with no caller.
- A debugger and a panic's trace do not need the chain: they read the
  unwind tables every build has.
- The flag reaches the program's Mete code, the standard runtime and its C.

## mete test {#build-test.test}

`mete test` runs every test of the project: unit tests, case tests and
test programs, in parallel, each with a time limit.

- Discovery: the `test` blocks of every module reached from the library
  and each program, and of each `.mete` file right in the project's
  `tests/` folder, each once; every case of `[test.cases]`; every
  `[[test.programs]]` program.
- A failing test does not stop the run: a panic, a leak or a time-out
  fails that test only, and the report names it with its place.
- Every test has a line, under the file it is in, with `ok` or `fail` and its
  time; the lines come in the order of the tests, each as soon as those
  before it have ended. Then the failures with what they said, a summary
  line with the counts and the time of the whole run, and the slowest tests
  when they took a second or more.
- `--verbose` (`-v`) shows what the tests that pass print too; `--quiet`
  (`-q`) leaves out the lines and keeps the failures and the summary.
- On a terminal the last line says what is being built or run, and is gone
  at the end; nothing of it goes to a pipe or a file. Colours are left out
  there too, and with `NO_COLOR`.

```text
stats.mete
    ok   median          0.01 ms
    fail parse errors    0.02 ms
tests/cases
    ok   hello.txt    2.81 ms

FAIL parse errors (stats.mete:74)
    panic: assert(parse_int("") == ParseError.Empty) failed

2 passed, 1 failed  in 241.5 ms
only these again: mete test --failed
```

- Jobs: a pool of worker processes, 4 by
  default (`--jobs N`), takes the tests one by one. A job that crashes
  fails only the test it was running; a fresh job takes its place and the
  run goes on.
- A test's time limit is 60 s (`--timeout`, `[test] timeout`); a test
  over it fails and its job is replaced.
- A program that a test started ends with the test at the latest.

`mete test` writes in one folder of the project, `build/tests/`: `state`, what
is remembered between the runs; `programs/`, the programs of the cases and the
test programs, built anew when something changed; `run/`, the programs of the
`test` blocks, gone at the end; `tmp/`, the folders of tests, where one that
failed keeps its own until the next run. A `.gitignore` in it keeps it out of git. A
workspace that is tested as one has one such folder, in its root. For a file
outside a project all this is in a temporary folder of the system.

### Picking tests {#build-test.select}

```text
mete test [PATH…] [PATTERN…] [--skip PATTERN]… [--exact] [--regex] [--list]
```

(positional patterns)

- A `PATH` is a workspace package, a folder or a file: only the tests
  in it.
- A `PATTERN` is a word found inside a test's name (any case), or a glob
  (`*`, `?`); `file.mete::name` is one test. `--exact` makes a pattern
  the whole name; `--regex` makes it a regular expression.
- `--skip PATTERN` leaves out what matches. `--list` prints the tests
  picked and runs none. `--kind unit|cases|programs` picks a kind.
- Nothing picked is an error that lists the nearest names.

- A bare word is a path when it exists on disk, else a name pattern.

### What broke, what changed {#build-test.failed}

- `--failed`: only the tests that failed in the last run (kept in
  `build/tests/`); when they pass, the next `--failed` runs all.
- `--changed`: the tests of the files changed since the last run in
  which every test passed (their hashes are kept in `build/tests/`; no git
  needed; a run narrowed to some tests by a name, a
  kind or `--failed` does not count), and of the modules that import them; a
  changed case runs, a changed program runs its cases.

### Case tests {#build-test.cases}

A case is a file with a command line and its expected output beside it. `mete test` runs it as a test: picked, run in parallel, timed and
reported like the others.

- `mete test --bless` rewrites the expectations that differ, showing the
  diff first; never in CI (`CI` set, or `--no-bless`). What it wrote counts
  as passed, a wrong output too: read the diff.
  The same for the files of `testing.snapshot` in `test` blocks
  ([std.testing](#std-testing.snapshot)).

- The command is the case file's first comment line, `// tally: list
  {file}` for a program `tally` (`<!-- tally: … -->` in Markdown; the second
  line when the first opens front matter); without one, `default`.
- The program runs in the project's folder, so `tests/data/x.csv` is found.
- Arguments are cut at spaces; `"two words"` in double quotes is one, and no
  shell reads the line: no `$NAME`, `*` or `|`. It cannot set an environment
  variable: give the program an option for the same.
  `{file}` is the case's path, `{tmp}` a folder of its own, made empty and
  removed after: the files written there are added to stdout as `---
  path` and their text, or `--- path: N bytes, sha256 HEX` for bytes.
- Beside the case: `.stdout`, `.stderr` (when not empty), `.exit` (when
  not 0) are the expectations; `.stdin` is the program's input.
- The program is built once for the run, in `mode` (expectations written
  by a release build need it: float digits).

### Test programs and expected panics {#build-test.programs}

- A `[[test.programs]]` program is built (dev, into `build/tests/`) and
  run from its package's folder (the nearest above its entry with a
  mete.toml: the project's, or its own when it is a package); it passes when it exits with 0 and, when
  `<entry>.stdout` is beside its entry, prints that. (Not `[[test]]`:
  TOML cannot hold that list beside the `[test]` table.)
- A test may expect a panic with a message it must contain.
- A test may ask for a fresh temporary folder, removed after.

- Written: `test "name" panics "message part"
  { }`; a test's temporary folder is `testing.tmp()` (std.testing).

### Reports for machines {#build-test.reports}

- `--json`: instead of the report for people, a JSON object a line:
  a test's result each, then the summary. Their shape:

  ```text
  {"type":"test","event":"passed","kind":"unit","name":"adds","place":"a.mete:3","ms":1.500,"output":""}
  {"type":"test","event":"failed","kind":"case","name":"tests/cases/x.txt","place":"tests/cases/x.txt","ms":20.000,"output":"stdout differs at line 1 …"}
  {"type":"summary","passed":1,"failed":1,"filtered":3,"ms":21.500}
  ```

  `kind` is `unit`, `case` or `program`; `output` is what a failure
  printed and why ("" for a pass). Results come in the order the tests are
  listed, not the order they ended.
- `--junit FILE`: the results also as JUnit XML, a `testcase` a test,
  a failed one with its `failure`.

## What a terminal is told {#build-test.status}

On a terminal, `mete build` and `mete test` say how they go with the
[Program Status Protocol](https://www.superlogical.com/rex/docs/build/program-status)
(`OSC 7501`): working, for tests with the percentage that ended, then done
or failed with the counts. A terminal that knows the protocol shows it on its
tab; any other ignores it. Nothing is sent to a pipe or a file, or when
`TERM` is `dumb`, `linux` or unset.

## The checks left {#build-test.checks}

The compiler leaves out a run-time check when the code above it shows that
it cannot fail. `mete check --checks` lists the ones it could not leave
out, in the package's own files: the place, the kind (`index`,
`slice`, `overflow`, `division`, `shift`, `exponent`), the code, what is
not known, and where those values come from. Of a `--release` build unless
a mode is given.

```text
fn pick
  a.mete:4:2  index  `a[i]`
    not known: `i < len(a)`
    `i` is a parameter (`i >= 0` is known)

1 check left in 1 function
```

What the compiler uses, within one function and the small functions
copied into it:

- the branches around the code (`if i < len(a)`, `while`), and an
  early `return`;
- the bounds of a `for`, and that a counter only grows or only shrinks;
- an `assert` above, and a check that already passed;
- the ranges of `+ - * / % & >>` and of casts that keep the value;
- the lengths of arrays, slices and strings, also in a field
  (`a.items`), until something may change them;
- in a `@gpu fn` with `workgroup: (...)`, that each part of `gpu.LocalId`
  is below that size.

It does not follow a product of two unknown values (`y * n + x <
len(a)`), a `match` on a `bool`, nor facts of a caller.

An `assert(i < len(a))` above it says so: one check in place of one at
every use of `i` below. "Made once before the loop" marks a check that runs
in each turn only when the one before the loop fails.

Not listed, since no fact leaves them out: a map's missing key, `pop` of an
empty array, a string's slice, `**` that overflows, an integer that is no
`char`.

`--json` prints an object a line, then the summary:

```text
{"type":"check","kind":"index","function":"pick","place":"a.mete:4:2","code":"a[i]","missing":["i < len(a)"],"because":["`i` is a parameter (`i >= 0` is known)"],"before_loop":false}
{"type":"summary","checks":1,"before_loop":0,"functions":1}
```

After `mete prove`, `mete check --checks --proven` lists first the checks
a proof took out, then those left (with `--json`, lines of
`"type":"proven"`).

## A build that knows how the program runs {#build-test.pgo}

Profile-guided optimization is two builds with a run between
them:

```text
$ mete build --release --pgo-gen app.mete -o app
$ ./app typical input
$ mete build --release --pgo-use default.pgo app.mete -o app
```

- `--pgo-gen` builds the program with a counter in every block of every
  function, std's and the runtime's too. When the process ends (by
  `main` returning or by `exit`; not when a signal kills it) it writes
  what it counted to `default.pgo` in the folder it ends in, or to the
  file `METE_PGO_FILE` names (`%p` in the name is the process's number,
  for programs that run several at a time). A file that cannot be written
  is a warning on stderr; the exit status stays the program's own.
- The profile is text: `mete pgo 1`, then for each function a line
  `fn HASH N NAME` and a line of its `N` counts. `mete pgo merge A B -o
  ALL` adds the counts of several runs.
- `--pgo-use FILE`, or `[build] pgo = "FILE"` in mete.toml for every
  release build of the project, gives the optimizer the counts: the
  blocks that never ran or ran rarely go out of the way and get the
  registers last, a call that ran often is inlined where a guess would
  not, a function that never ran is copied nowhere, and a loop that never
  ran or took few turns is neither unrolled nor made a vector loop.
- `HASH` is of the function's form, not of its place in the file. A
  function that changed since the profile was made gets no counts and is
  built as without a profile; the others keep theirs. So does a profile
  of an older build stay useful while the program changes.
- Both flags are for `--release` builds of a program for this machine
  ([E0081](../errors/E0081.md)).

## A build without the proven checks {#build-test.proven}

What is left out rests on `mete prove` being right. Each "proven" is an
`unsat` of its solver, and the solver's steps to it are checked by a small
separate checker ([std.smt](../lang/std/smt.md#std-smt.proofs)): a wrong
step is an error, and the check stays. How a function
becomes the question, and the question clauses, is not checked that way.

```text
mete prove app.mete
mete build --release app.mete -o app
```

`mete prove` keeps its answers in the compiler's cache folder. A
`--release` build leaves out each check that is proven, contracts and
those of the code alike, and gives the optimizer what is proven as facts.
Contracts then make a program faster, not slower: the more they say, the
fewer checks are left. No flag asks for it: a
contract written is not to cost until someone finds a flag. A build
proves nothing itself: without an answer kept for a function as it is
now, its checks are made.

- `--no-proven`, or `proven = false` under `[build]` in mete.toml for
  the package's builds, makes every check, also the proven ones: for the
  one who looks for a wrong program, or wants the same program on a
  machine where nothing was proven.
- `--proven` (or `proven = true` in mete.toml) is the same `--release`
  build, and a note says how many checks are left. The flag is over what
  mete.toml says, and over its `release = "fast"`: a proof rests on the
  overflow checks before it.
- What it costs a build: a program with a function something is proven
  of is lowered a second time, to make the questions the answers are
  looked up by (about a third more of the time for that stage);
  a program with none, nothing.

What it is worth depends on what the checks cost (arm64):
brotli's fast encoder, its contracts proven, takes 19 % less time than with
them checked, and 15 % less than with six of its blocks under
`@checks(false)`; `adler32` of std.compress takes 16 % less. Code whose
inner loops make no checks anyway, as in std.crypto, or whose checks there
are not proven, as in `deflate`, is as fast as before.

- An answer is for the function as it was asked: its code, the contracts
  of what it calls, the constants it reads. Any of them changed, its checks
  are back until `mete prove` is run again. A module proven alone is proven
  in the programs that import it.
- What is not proven is checked, and with `--proven` a note says how
  many such checks there are.
- A proof can rest on something no `--release` build checks: an `unchecked
  index`, a `@forall` in a `@requires`. When that is not proven itself, the
  checks that rest on it stay.
- A slice made of a raw pointer (`p.slice(n)`) panics here when its length
  is negative or more than memory can hold: the proofs take that for
  granted, and a plain build does not check it.
- What runs while a panic unwinds (a `defer`, a destructor) keeps its
  checks: a proof is of runs without a panic.
- `--dev` and `--fast` builds take no proofs: in `--dev` every check
  runs, so a wrong "proven" is met there. `[build] proven` does nothing
  in them; the flag says so.

## Exit statuses {#build-test.exit}

| Status | `mete build` | `mete test` |
|---|---|---|
| 0 | every program built | every test picked passed (or `--list`) |
| 1 | a program did not compile | a test failed, timed out or nothing was picked |
| 2 | the command line or `mete.toml` is wrong | the same |

## Workspaces and dependencies {#build-test.workspace}

- `[workspace] members = […]`: `mete build` and `mete test` at the root
  do all members; one `build/`.
- `[workspace] members = ["a", "b"]` in the root's mete.toml (a
  `[package]` there is optional; list `"."` to include it):
  `mete build` there builds every member into the root's one `build/`, with
  `--bin NAME` the one that has such a program; `mete test` there tests every
  member, `mete prove` proves them, `mete clean` removes that `build/`. Two
  members with a program of one name and profile are an error. A member
  that is built in its own folder has its own `build/`.
- Dependencies by `path` or by `git` (a URL or a local path) with one of
  `rev`, `tag`, `branch` (none: the default branch), and `dir` for a package
  in a folder of the repository:

  ```toml
  [dependencies]
  units = { git = "https://example.com/units", tag = "v1.2.0" }
  icons = { git = "https://example.com/canvas", tag = "v1.0.0", dir = "icons" }
  ```

  A version alone (`units = "1.2"`) is an error: there is no registry.
- What a package's own mete.toml names is fetched too, down to the last. See
  [packages](#build-test.packages).
- `mete install [DIR]` builds a project's programs in release and puts
  them in `~/.mete/bin` (`$METE_HOME/bin`); `mete install --git URL
  [--tag T]` installs a repository's; `mete uninstall NAME`.

## Packages {#build-test.packages}

No registry: packages come from Git repositories and
folders.

    mete add acme:canvas          # github.com/acme/canvas.git, its newest version
    mete add acme:canvas@v1       # the newest v1.x.y
    mete add acme:canvas/icons    # the package in its folder `icons`
    mete add https://gitlab.com/x/y.git@v0.2.0
    mete add ../canvas                    # a folder
    mete add acme:canvas --name o # imported as "o"
    mete remove canvas

- `mete add` writes the line into mete.toml (the whole URL; comments and order
  stay), fetches the package and all it needs, and lists them. When anything
  fails, mete.toml and mete.lock stay as they were. `a/b` alone is refused: it
  may be a folder. A repository without version tags is taken at its default
  branch.
- Fetched packages are in one place for all projects, a folder a version:
  `~/.mete/pkg/github.com/acme/canvas/v1.0.0` (`$METE_HOME/pkg`); a
  `rev`, a branch or no reference has its commit's first 12 digits for a name.
  Files there are read-only. What is there is used without the network;
  `mete clean --packages` removes all of it.
- One version of a repository is taken in a build: the greatest tag anyone asks
  for, never a newer one. Two major versions (`v1`, `v2`), or a branch beside a
  version, are an error that shows both ways there; a branch or a commit is
  settled by naming the repository in the project's own mete.toml. `v0.x` counts
  as one major version. A tag that is no version (`nightly`) is only itself.
- `mete.lock`, beside mete.toml, is written by the build and belongs in version
  control: per repository the reference, the commit and the SHA-256 of the
  contents. The SHA-256 is of a line a file, sorted by path, `f HASH PATH`
  (`HASH`: SHA-256 of the file; for a link `l` and the hash of what it points
  to). A tag that was moved and contents that are others are errors.
- `mete update [NAME…]` forgets what the lock says of a repository (by name or
  URL; none: of all), and the next build asks again. `mete update --verify`
  compares the fetched files with the lock.
- `mete vendor` copies the packages into `vendor/`, where builds of the project
  look first: they then need neither the network nor `~/.mete/pkg`.
- `mete.local.toml`, beside mete.toml and not in version control, puts folders in
  the stead of repositories, for all packages of the build:

  ```toml
  [replace]
  "https://github.com/acme/parser.git" = "../parser"
  ```

  A build that uses it says so and leaves mete.lock alone. Only the project's own
  is read.
- A fetched package may name by `path` what is in its own repository. A path
  that leads out of it is an error.
- No script of a package is ever run. Git's submodules are not fetched.

## Mistakes in mete.toml {#build-test.errors}

Each is an error of `mete build` and `mete test` with the line in
`mete.toml`:

- a `[[bin]]` or `[[test.programs]]` without `name` or `entry`, or with
  an entry that does not exist, or two of one name;
- two programs of the same name;
- `-o` with more than one program;
- a `[test.cases] dirs` folder that does not exist, or a `program` that
  is no `[[bin]]`;
- a `timeout` that is not a duration (`"60s"`, `"500ms"`).
