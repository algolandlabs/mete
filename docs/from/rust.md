# Coming from Rust {#from-rust}

Ownership is there, lifetimes are not: a view lives in locals, parameters
and return values, and never in a struct. `?` does not propagate errors;
`try` does.

| Rust | Mete | More |
|---|---|---|
| `let x = 5;` `let mut y = 5;` | `let x := 5`, `let mut y := 5` | [variables](#variables) |
| `a.wrapping_add(b)`, `checked_`, `saturating_` | `math.wrapping_add(a, b)`, `math.checked_add`, `math.saturating_add` | [std.math](#std-math) |
| `format!("{x:.2} {n:>5}")` | `"{x:.2} {n:5}"`: any string literal | [std.fmt](#std-fmt) |
| `println!("{x:?}")`, `dbg!(x)` | `print(x)`, `x ?` | [guide](#guide.syntax) |
| `Result<T, E>`, `f()?` | `E!T`, `try f()` | [errors](#errors) |
| `Box<dyn Error>`, `anyhow` | `!T`: the compiler collects the errors | [errors](#errors) |
| `unwrap_or(x)`, `let … else` | `f() else x`, `f() else { return }` | [errors](#errors) |
| `Option<T>`, `if let Some(v) = x` | `?T`, `if let v := x` | [optionals](#guide.errors) |
| `match x { Some(v) if v > 3 => … }` | no guards: an `if` in the arm | [control flow](#control) |
| `loop { }`, `while let` | `while true { }`; `while true` with `else { break }` | [control flow](#control) |
| `iter().filter().map().collect()` | a `for` with `append` | [collections](#std-collections) |
| `Vec<T>`, `&[T]`, `&mut [T]`, `HashMap` | `[..]T`, `[]T`, `[]mut T`, `map[K]V` | [types](#guide.types) |
| `fn f(x: &T)`, `&mut T`, `T` | `x: T`, `x: mut T`, `x: own T`; the caller writes no `&` | [memory](#memory) |
| `String`, `&str` | `str`: one type, copying is free | [strings](#guide.strings) |
| `impl T { }` | methods inside the `struct` | [structs](#structs) |
| `trait`, `impl Trait for T` | `interface`; a type with the methods fits by itself | [interfaces](#interfaces) |
| `<T: Ord>` | `[T: Ordered]` | [generics](#generics) |
| `s.parse::<i64>()` | `s.parse_int()`: a `?i64`, so `else` and not `try` | [strings](#guide.strings) |
| `Box<T>`, `Arc<Mutex<T>>` | `mem.Box[T]`, `task.Shared[task.Mutex[T]]` | [std.mem](#std-mem), [std.task](#std-task) |
| `Drop` | `fn drop(mut self)` | [destructors](#memory.drop) |
| `macro_rules!`, `#[derive]` | code run while compiling, `@typeInfo` | [generics](#generics) |
| `mod a; use a::b;` | `const a := @import("a.mete")`, `const b := a.b` | [modules](#modules) |
| `#[test] fn` | `test "name" { }` | [testing](#testing) |
| `unsafe { }` | no keyword: raw pointers are plain types | [low level](#lowlevel) |

```mete
const std := @import("std")
const math := std.math

error ReadError {
	Empty
	Bad(text: str)
}

fn number(s: str) -> ReadError!i64 {
	if s == "" {
		return ReadError.Empty                  // no `Err(…)` around it
	}
	s.parse_int() else { return ReadError.Bad(s) }
}

fn sum(items: []str) -> !i64 {
	let mut total := 0
	for s in items {
		total += try number(s)                  // `number(s)?`
	}
	total
}

fn add_all(out: mut [..]i64, xs: []i64) {       // `&mut Vec<i64>`, `&[i64]`
	for x in xs {
		if x % 2 == 0 {
			out.append(x * 10)
		}
	}
}

struct Queue {
	items: [..]str = []

	fn next(mut self) -> ?str {
		if len(self.items) == 0 {
			return none
		}
		self.items.pop()                        // the item itself, no `Option`
	}
}

fn largest[T: Ordered](xs: []T) -> ?T {
	if len(xs) == 0 {
		return none
	}
	let mut best := xs[0]
	for x in xs {
		if x > best {
			best = x
		}
	}
	best                                        // no `Some(…)` around it
}

fn main() {
	print(math.wrapping_add(250 as u8, 10))     // 4
	print(sum(["1", "2"]) else -1)              // 3
	print(sum(["1", "x"]))                      // ReadError.Bad(text: "x")
	let mut out: [..]i64
	add_all(out, [1, 2, 3, 4])
	print(out)                                  // [20, 40]
	let mut q := Queue{items: ["a", "b"]}
	while true {                                // `while let Some(s) = q.next()`
		let s := q.next() else { break }
		print(s)                                // a
	}
	print(largest([3, 9, 4]))                   // 9
	let a := [..][1, 2]
	let b := a                                  // moved
	// print(a)                                 // ERROR: `a` was moved
	print(b)                                    // [1, 2]
}
```

## Mistakes {#from-rust.mistakes}

- `f()?` compiles, prints the value in `--dev` and does not leave the
  function. Write `try f()`.
- `let v = &xs[1..]` is `let v := xs[1..]`; `&x` is a raw pointer.
- A struct with a borrowed field (`struct P<'a> { s: &'a str }`): a `str`
  may be kept as it is; of an array keep a copy, or indexes.
- `xs[i]` of a type that moves is an error: `xs[i].clone()`, or
  `mem.take(xs[i])` to leave an empty one there.
- `pop()` gives the item and panics on an empty array; `remove(i)` gives
  nothing back: read the item first.
- Arguments with a default are given by name: `f(x, tol: 0.1)`.
