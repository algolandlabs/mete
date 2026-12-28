# Coming from TypeScript {#from-typescript}

The types are real here: they stay while the program runs, and `any` does
not switch them off. There is one kind of "nothing" (`none`), and calls
that wait need no `await`.

| TypeScript | Mete | More |
|---|---|---|
| `const x = 5`, `let y = 5` | `let x := 5`, `let mut y := 5` | [variables](#variables) |
| `number` | `i64` and `f64`, which do not mix | [types](#guide.types) |
| `` `${x} ${y.toFixed(2)}` `` | `"{x} {y:.2}"` | [std.fmt](#std-fmt) |
| `throw`, `try { } catch (e) { }` | `return MyError.Bad`, `f() else \|e\| { }` | [errors](#errors) |
| `T \| undefined`, `x ?? y`, `x?.a` | `?T`, `x else y`, `if let v := x { v.a }` | [optionals](#guide.errors) |
| `===` | `==`, which compares contents | [operators](#operators) |
| `a && b`, `\|\|`, `!a` | `a and b`, `a or b`, `not a` | [operators](#operators) |
| `for (const x of xs)`, `xs.forEach` | `for x in xs` | [control flow](#control) |
| `xs.map(f).filter(g)` | a `for` with `append` | [arrays](#guide.collections) |
| `T[]`, `Map<K, V>`, `Set<T>` | `[..]T`, `map[K]V`, `Set[T]` | [std.collections](#std-collections) |
| `type S = { kind: "a", n: number } \| …` | `enum S { A(n: f64), … }` and `match` | [enums](#enums) |
| `interface P { x: number }` for data | `struct P { x: f64 }` | [structs](#structs) |
| `interface` for behaviour | `interface`, fits by its methods | [interfaces](#interfaces) |
| `class` with `constructor` | `struct`, `P{x: 1.0}` | [structs](#structs) |
| `{ ...p, x: 2 }` | `let mut q := p`, `q.x = 2.0` | [structs](#structs) |
| `(x: number) => x + 1` | `fn(x: i64) -> i64 { x + 1 }` | [functions](#functions) |
| `function f<T extends P>(x: T)` | `fn f[T: P](x: T)` | [generics](#generics) |
| `async` / `await`, `Promise.all` | a plain call; `task.spawn`, `join_all` | [concurrency](#concurrency) |
| `import { a } from "./m"`, `export` | `const a := @import("m.mete").a`, `pub` | [modules](#modules) |
| `JSON.parse(s) as T` | `try json.decode[T](s)`: checked | [std.json](#std-json) |
| `package.json`, `npm i x` | `mete.toml`, `mete add x` | [packages](#build-test.packages) |
| `it("…", () => expect(a).toBe(b))` | `test "…" { assert(a == b) }` | [testing](#testing) |

```mete
const std := @import("std")
const json := std.encoding.json
const task := std.task

enum Shape {                                    // { kind: "circle", r } | …
	Circle(r: f64)
	Square(side: f64)
}

fn area(s: Shape) -> f64 {
	match s {
		Circle(r) => 3.14 * r * r
		Square(a) => a * a
	}
}

struct User {
	name: str
	age: ?i64 = none
}

fn load(id: i64) -> i64 {                       // no `async`
	id * 10
}

fn main() -> ! {
	print("{area(Shape.Square(3.0)):.1}")       // 9.0

	let u := try json.decode[User]("\{\"name\": \"Ali\"\}")
	print(u.age else 18)                        // 18
	let mut older := u                          // { ...u, age: 40 }
	older.age = 40
	print("{older.age} {u.age}")                // 40 none

	let xs := [1, 2, 3]
	let mut big: [..]i64
	for x in xs {
		if x > 1 { big.append(x * 100) }
	}
	print(big)                                  // [200, 300]

	let a := task.spawn(fn() -> i64 { load(1) })
	let b := task.spawn(fn() -> i64 { load(2) })
	print((try a.join()) + (try b.join()))      // 30
	print("salom" == "sa{"lom"}")               // true
}
```

## Mistakes {#from-typescript.mistakes}

- `x?` and `x!` are not about "nothing": `x ?` is the debug probe.
- `let` does not mean "may change": `let mut` does.
- An array given to another name moves: `xs.clone()` for a second one.
- An error must be taken care of where it comes: a call that may fail does
  not compile without `try`, `else` or `let _ :=`.
- `len(s)` counts bytes, not UTF-16 units: `s.char_count()`.
- In a page the program is a `web` module: [WebAssembly](#wasm).
