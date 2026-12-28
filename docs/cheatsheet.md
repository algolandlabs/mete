# Cheat sheet {#cheatsheet}

How it is written, one form a line. The reasons are in the
[guide](#guide) and the language pages.

## Values {#cheatsheet.values}

| Write | For |
|---|---|
| `let x := 5` | a name; the type is found |
| `let x: i32 = 5` | with its type |
| `let mut x := 5`, `x += 1` | one that changes |
| `const MAX := 100` | known while compiling |
| `let a, b := f()` | both parts of a pair |
| `x as f64` | another number type |
| `if c { 1 } else { 2 }` | a value by a condition |
| `x ?` | shows `x` while debugging |

## Text {#cheatsheet.text}

| Write | For |
|---|---|
| `"{name}: {sum}"` | values in a text |
| `"{x:.2}"`, `"{n:5}"`, `"{n:<5}"`, `"{n:x}"` | two digits after the point, 5 wide, to the left, hexadecimal |
| `"\{"` | a brace |
| `` `C:\new` `` | nothing in it is special |
| `s.split(",")`, `s.trim()`, `s.lines()` | parts of it |
| `s.parse_int() else 0` | a number in it |
| `for ch in s { }` | its characters |
| `len(s)`, `s.char_count()` | bytes, characters |

## Lists and maps {#cheatsheet.lists}

| Write | For |
|---|---|
| `[1, 2, 3]` | a fixed number of items |
| `let mut xs: [..]i64 = []` | a list that grows |
| `xs.append(4)`, `xs.pop()`, `xs.sort()` | changing it |
| `xs[0]`, `xs[1..3]`, `len(xs)` | an item, a part, how many |
| `let mut m: map[str]i64 = {}` | values by key |
| `m["a"] = 1`, `m["a"]` | put, read (a panic when it is not there) |
| `m.get("a", default: 0)`, `"a" in m` | read, ask |

## Flow {#cheatsheet.flow}

| Write | For |
|---|---|
| `if a and not b { } else if c { } else { }` | choosing |
| `for i in 0..n { }` | `0` to `n - 1` |
| `for x in xs { }`, `for i, x in xs { }` | items, with their index |
| `for k, v in m { }` | a map |
| `while c { }`, `break`, `continue` | repeating |
| `match x { 1, 2 => a, 3..9 => b, _ => c }` | cases |
| `defer f.close()` | when the block ends |

## Functions and types {#cheatsheet.types}

| Write | For |
|---|---|
| `fn f(a: i64, b: str = "x") -> bool { a > 0 }` | a function; `b` is given as `b: "y"` |
| `x: T`, `x: mut T`, `x: own T` | reads, changes, takes |
| `fn(x: i64) -> i64 { x * 2 }` | a function as a value |
| `struct P { x: i64, y: i64 = 0 }`, `P{x: 1}` | fields |
| `fn len(self)`, `fn add(mut self, n: i64)` | methods, inside the struct |
| `enum E { A, B(n: i64) }`, `E.B(1)` | one of a few |
| `match e { A => 0, B(n) => n }` | which one |
| `fn max[T: Ordered](a: T, b: T) -> T` | for any type |
| `interface Shape { fn area(self) -> f64 }` | what a type has to have |

## Nothing, and errors {#cheatsheet.errors}

| Write | For |
|---|---|
| `?T`, `none` | maybe a value |
| `error Bad { Empty, At(line: i64) }` | reasons |
| `fn f() -> Bad!i64`, `-> !i64`, `-> !` | may fail: for these reasons, any, without a value |
| `return Bad.Empty` | fails |
| `try f()` | the value, or leaves with the error |
| `f() else 0`, `f() else return` | another value, or leaving |
| `f() else \|e\| { print(e); 0 }` | with the error at hand |
| `if let v := f() { } else { }` | when there is one |
| `let _ := f()` | does not matter |

## Files, tests, commands {#cheatsheet.project}

| Write | For |
|---|---|
| `const std := @import("std")` | the library |
| `const util := @import("util.mete")` | a file; it gives what is `pub` |
| `fn main() -> ! { }` | the start; may use `try` |
| `test "name" { assert(f(1) == 2) }` | a test, beside the code |
| `mete run`, `mete check`, `mete test`, `mete fmt FILE` | daily work |
| `mete build --release` | a program to keep |
| `mete doc str.split`, `mete explain E0032` | help |

The words that cannot be names are in [the guide](#guide.syntax).
