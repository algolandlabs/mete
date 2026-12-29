# Start a project {#howto-project}

```text
$ mete new salom
created package `salom` in salom
$ cd salom
$ mete run
Hello, world!
$ mete test
...
2 passed, 0 failed  in 240.5 ms
```

`mete new` makes `mete.toml`, `main.mete` and `tests/`. One file alone
needs no project: `mete run a.mete`.

| You want | Do |
|---|---|
| an executable to give away | `mete build --release`: `build/app/release/salom` |
| only the errors | `mete check` |
| the layout made even | `mete fmt main.mete` |
| arguments for the program | `mete run -- a.txt --verbose` |
| a library of somebody | `mete add owner:repo`, then `@import("name")` |
| code in another file | `const util := @import("util.mete")`, and `pub` before what it gives ([modules](#modules)) |

A program is one file with no other part: copy it to a machine of the same
system and it runs. More: [building and testing](#build-test).
