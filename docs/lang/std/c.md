# std.c {#std-c}

`std.c` is a C frontend written in Mete: it reads C as a C compiler
for a target reads it. `@cImport`, `mete bind` and the C compiler of
`[c] sources` are built on it. Each stage is a module; each takes the one before's output.

| Module | Input → output |
|---|---|
| `c.lex` | C text → preprocessing tokens (`lex.lex(file, text, &ds)`), phases 1–3 of C17 5.1.1.2 |
| `c.pp` | a main file → the expanded tokens and the macros defined at its end (`pp.preprocess(main, text, opts, target, &ds)`, C17 6.10) |
| `c.ppexpr` | the tokens of a `#if` → its value (C17 6.10.1) |
| `c.builtin_headers` | the headers a C compiler brings itself: `stddef.h`, `stdarg.h`, `stdint.h`, `limits.h`, `float.h`, ... (`builtin_headers.get(name)`) |
| `c.target` | a target by name (`target.find("x86_64-linux-gnu")`): its predefined macros, scalar sizes, answers to `__has_feature` and friends, system folders |
| `c.parse` | the preprocessed tokens → an `ast.Unit` of declarations (`parse.unit_of(out, target, &ds)`; function bodies are skipped for now) |
| `c.ast` | the unit: types, records, enums, expressions and declarations, as arrays indexed by `i64` |
| `c.sema` | a unit on a target → sizes, alignments and field offsets by the target's ABI (`sema.new(unit, target)`, then `sm.layout(record)`) |
| `c.consts` | the values and C types of enumerators and object-like macros (`consts.compute(sema, out.expansions)`) |
| `c.diag` | positions and the errors and warnings every stage adds to one `Diags` |

The targets: `aarch64-macos`, `x86_64-macos`, `aarch64-linux-gnu`,
`x86_64-linux-gnu`, `x86_64-windows-gnu`, `x86_64-windows-msvc`,
`thumbv7em-none-eabihf`. Their tables (`lib/std/c/targets/`) are what clang
says of each.

```mete
const c := @import("std").c

fn main() {
	let t := c.target.find("x86_64-linux-gnu") else panic("no such target")
	let text := "#include <stdint.h>\n#define LIMIT (1u << 4)\nstruct point \{ int8_t tag; int64_t x; \};\n"
	let mut ds := c.diag.Diags{items: []}
	let opts := c.pp.Options{include_dirs: [], system_dirs: [], builtin_headers: true, target_dirs: [], predefined: t.predefined, defines: [], undefines: [], macro_files: []}
	let out := c.pp.preprocess("point.h", text, opts, t.clone(), &ds)
	let unit := c.parse.unit_of(out, t, &ds)
	let mut sm := c.sema.new(unit.clone(), t.clone())
	for r in 0..len(unit.records) {
		if unit.records[r].tag == "point" {
			let l := sm.layout(r) else panic("no layout")
			print("{l.size} {l.align} {l.fields[1].bit / 8}")    // 16 8 8
		}
	}
	for k in c.consts.compute(sm, out.expansions.clone()) {
		if k.name == "LIMIT" {
			print("{k.ty} {k.bits}")    // unsigned int 16
		}
	}
	print(len(ds.items))    // 0
}
```

`stdint.h` above is std.c's own (`builtin_headers`): with no sysroot,
the headers a C compiler brings itself are still there. A system
header (`<stdio.h>`) needs the target's sysroot in `target_dirs`
(`t.sysroot(given)` finds one, `t.system_dirs(root)` gives its folders).

Errors do not stop a stage: each is added to the `Diags` with its
position (`d.text()` is `file:line:col: error: message`), and the stage
goes on, so one run reports many.
