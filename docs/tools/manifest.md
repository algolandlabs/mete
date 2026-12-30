# mete.toml {#manifest}

A folder with a `mete.toml` is a project. The smallest one:

```toml
[package]
name = "salom"
version = "0.1.0"
```

A key that is not listed here is an error, so a misspelled one is found.
Paths are from the folder of the file. Mistakes are
[E0057](../errors/E0057.md).

## package {#manifest.package}

| Key | Means | When not written |
|---|---|---|
| `name` | what others import it by; letters, digits, `_`, no digit first | needed |
| `version` | `"1.2.0"` | needed |
| `entry` | the file with `main` | `main.mete` |
| `profile` | what the programs are [built for](#profiles) | `app` |

A package others import has a `lib.mete` beside it: that is its root.

## bin {#manifest.bin}

One table a program, when there are several:

```toml
[[bin]]
name = "tally"
entry = "src/main.mete"

[[bin]]
name = "page"
entry = "src/page.mete"
profile = "web"             # its own; else the package's
```

## lib {#manifest.lib}

The library for [other languages](#c.export) that `mete build` makes of the project, beside its programs: the files of
`mete build --lib`, in `build/PROFILE/MODE/`. The table may be empty.

| Key | Means | When not written |
|---|---|---|
| `name` | `libNAME.so`, `libNAME.a`, `NAME.h` | the package's `name` |
| `entry` | the file it begins with | `lib.mete` |

`mete build --lib` makes only the library, also in a project without this table.

## dependencies {#manifest.dependencies}

```toml
[dependencies]
util = { path = "../util" }
canvas = { git = "https://github.com/acme/canvas.git", tag = "v1.0.0" }
icons = { git = "https://example.com/canvas", tag = "v1.0.0", dir = "icons" }
```

The name on the left is the one in `@import("util")`; `std` and `vendor` are
taken. Exactly one of `path` and `git`. With `git`: one of `tag`, `rev`,
`branch`, or none for the default branch; `dir` is the package's folder in the
repository. `mete add` writes these lines. See
[packages](#build-test.packages).

## build {#manifest.build}

| Key | Means | When not written |
|---|---|---|
| `release` | `"safe"` or `"fast"`: what `--release` is | `"safe"`: overflow is checked |
| `target-cpu` | `"baseline"` (any machine of the target) or `"native"` (this one) | `"baseline"` |
| `proven` | `true`: release builds [leave out what is proven](#build-test.proven) | `false` |
| `pgo` | the merged [profile](#build-test.pgo) for release builds | none |
| `libc` | Linux: `"auto"`, `"none"`, `"system"` ([which C library](#c.manifest.libc)) | `"auto"` |

## test {#manifest.test}

| Key | Means |
|---|---|
| `[test] timeout` | one test's limit: `"60s"`, `"500ms"`, `"2m"` |
| `[test.cases]` | [case tests](#build-test.cases): `dirs`, `program`, `extension` or `extensions`, `default`, `mode`, `tmp` |
| `[[test.programs]]` | programs run as tests: `name`, `entry` |

## c {#manifest.c}

`[c]`: `include`, `sources`, `link`, `lib_dirs`, `flags`; the same in
`[c.macos]`, `[c.linux]`, `[c.windows]`, `[c.unix]`, `[c.bsd]` and others, which
add to it on that system, and `frameworks` in `[c.macos]`. See
[C in mete.toml](#c.manifest).

`[bindings]` makes the package of a C library ([bindings](#c.bindings)).
`[vendor.NAME]` takes another version of a bundled one: `version`, then `path`
or `system = true`, `out`, `targets` ([vendor](#c.manifest.vendor)).

## The rest {#manifest.more}

| Table | Means |
|---|---|
| `[profile.NAME]` | a [profile](#profiles.manifest) of one's own: `base` and the switches |
| `[wasm]` | `import_module` (the object a `web` module imports from, `"env"`), `runner` (`"wasmtime"` or `"node"`) |
| `[lint] deny` | `["lowlevel"]`: [E0075](../errors/E0075.md) for raw pointers and the like |
| `[comptime] steps` | how many steps one `const` may take (10 million) |
| `[workspace] members` | [several projects built as one](#build-test.workspace) |
