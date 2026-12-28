# Coming from Python {#from-python}

Mete reads much like Python with braces, and is checked before it runs.
Types are written where a function begins and guessed everywhere else.

| Python | Mete | More |
|---|---|---|
| `x = 5`, `x = 6` | `let mut x := 5`, `x = 6`; `let` when it never changes | [variables](#variables) |
| integers of any size | `i64`, which panics when too large; `big.Int` | [std.big](#std-big) |
| `a / b`, `a // b` | `a as f64 / b as f64`, `a / b` (toward zero) | [operators](#operators) |
| `f"{x:.2f} {n:>5}"` | `"{x:.2} {n:5}"` | [std.fmt](#std-fmt) |
| `raise ValueError(…)` | `return MyError.Bad(…)` | [errors](#errors) |
| `try: … except E as e:` | `f() else \|e\| { … }`, or `match f() { … }` | [errors](#errors) |
| `None`, `if x is not None` | `none` in a `?T`, `if let v := x` | [optionals](#guide.errors) |
| `for i, x in enumerate(xs)` | `for i, x in xs` | [control flow](#control) |
| `for i in range(0, 10, 2)` | `for i := 0; i < 10; i += 2` | [control flow](#control) |
| `[x * 2 for x in xs if x > 1]` | a `for` with `append` | [arrays](#guide.collections) |
| `a if c else b` | `if c { a } else { b }` | [control flow](#control) |
| `list`, `dict`, `set` | `[..]T`, `map[K]V`, `std.collections.Set[T]` | [std.collections](#std-collections) |
| `xs[-1]`, `xs[1:3]` | `xs[len(xs) - 1]`, `xs[1..3]` | [arrays](#guide.collections) |
| `d.get(k, 0)`, `k in d` | `d.get(k, default: 0)`, `k in d` | [maps](#map) |
| `class C: def __init__` | `struct C { }`, `C{field: v}` | [structs](#structs) |
| inheritance | an `interface`, or an `enum` | [interfaces](#interfaces) |
| `__str__`, `__eq__`, `__add__` | `format`, `eq`, `add` | [interfaces](#interfaces) |
| `def f(x, tol=1e-9)` | `fn f(x: f64, tol: f64 = 1e-9)`, called `f(x, tol: 0.1)` | [functions](#functions) |
| `lambda x: x + 1` | `fn(x: i64) -> i64 { x + 1 }` | [functions](#functions) |
| `with open(p) as f:` | `let f := try fs.open(p)`: it closes itself | [files](#howto-files) |
| `b = a` is the same list | the list moves to `b`; `a.clone()` for two | [memory](#memory) |
| `import a`, `from a import b` | `const a := @import("a.mete")`, `const b := a.b` | [modules](#modules) |
| `if __name__ == "__main__":` | `fn main() { }` | [functions](#functions) |
| `def test_x(): assert …` | `test "x" { assert(…) }` | [testing](#testing) |
| `numpy` | `std.nd` | [arrays](#ndarray) |

```mete
error AgeError {
	Negative(n: i64)
	NotNumber(text: str)
}

fn age(text: str) -> !i64 {
	let n := text.trim().parse_int() else { return AgeError.NotNumber(text) }
	if n < 0 {
		return AgeError.Negative(n)             // raise
	}
	n
}

struct User {
	name: str
	tags: [..]str = []

	fn format(self) -> str {                    // __str__
		"<{self.name}>"
	}
}

fn scale(xs: []f64, by: f64 = 2.0) -> [..]f64 {
	let mut out: [..]f64
	for x in xs {
		out.append(x * by)
	}
	out
}

fn main() {
	print(7 / 2)                                // 3
	print(7 as f64 / 2.0)                       // 3.5
	for text in ["30", "-1", "x"] {
		let n := age(text) else |e| {           // except
			print("bad: {text}")                // bad: x
			0
		}
		print(n)                                // 0
	}

	let mut u := User{name: "Ali"}
	u.tags.append("yangi")
	print("{u} {u.tags}")                       // <Ali> ["yangi"]

	print(scale([1.0, 2.0]))                    // [2.0, 4.0]
	print(scale([1.0, 2.0], by: 0.5))           // [0.5, 1.0]

	let mut counts: map[str]i64 = {}
	for w in "a b a".split(" ") {
		counts[w] = counts.get(w, default: 0) + 1
	}
	for w, n in counts {
		print("{w} {n}")                        // b 1
	}
	let double := fn(x: i64) -> i64 { x * 2 }
	print(double(21))                           // 42
}
```

## Mistakes {#from-python.mistakes}

- `x := 5` alone does not make a name: `let x := 5`.
- `if xs:` does not compile: `if len(xs) > 0`.
- `"a" + "b"` is `"{"a"}{"b"}"`: put the values into one string.
- `len(s)` counts bytes: `s.char_count()` for characters.
- `[]` has no type: `let mut xs: [..]i64 = []`.
- `parse_int()` gives a `?i64`, not an error: `else`, not `try`.
- Integers and floats do not mix: `n as f64 * 0.5`.
- `0 < x < 10` is `0 < x and x < 10`.
