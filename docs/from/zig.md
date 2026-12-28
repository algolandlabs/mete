# Coming from Zig {#from-zig}

`try`, `?T`, `E!T`, `defer`, `undefined`, `@import` and code that runs
while compiling look the same. What differs: values own their memory and
free it, no allocator is passed around, and there is no `comptime` word.

| Zig | Mete | More |
|---|---|---|
| `const x: u32 = 5; var y: u32 = 5;` | `let x: u32 = 5`, `let mut y: u32 = 5` | [variables](#variables) |
| `a +% b`, `a +\| b`, `@addWithOverflow` | `math.wrapping_add`, `math.saturating_add`, `math.checked_add` | [std.math](#std-math) |
| `std.debug.print("{d:.2}\n", .{x})` | `print("{x:.2}")` | [std.fmt](#std-fmt) |
| `const E = error{ A, B };` | `error E { A, B(text: str) }`: may carry data | [errors](#errors) |
| `f() catch x`, `catch \|e\| …` | `f() else x`, `else \|e\| …` | [errors](#errors) |
| `x orelse y`, `x.?` | `x else y`, `x else panic("…")` | [optionals](#guide.errors) |
| `if (x) \|v\|` | `if let v := x` | [optionals](#guide.errors) |
| `while (it.next()) \|v\|` | `for v in it` | [iterators](#interfaces) |
| `for (xs, 0..) \|x, i\|` | `for i, x in xs` | [control flow](#control) |
| `switch (x) { … }` | `match x { … }` | [control flow](#control) |
| `errdefer` | a destructor, or `defer` with a flag | [errors](#errors) |
| `ArrayList(T)`, `allocator` | `[..]T`; `context.allocator = arena` for a block | [allocators](#memory.allocators) |
| `fn List(comptime T: type) type` | `struct List[T]` | [generics](#generics) |
| `comptime`, `inline for` | a `const`, or a `for` over what is known | [generics](#generics) |
| `anytype` | `[T]`, `[T: Interface]` | [generics](#generics) |
| `@intCast(x)`, `@floatFromInt(x)` | `x as i32`, `x as f64` | [operators](#operators) |
| `union(enum)` | `enum` with data | [enums](#enums) |
| `@cImport({ @cInclude("a.h"); })` | `@cImport("a.h")` | [C](#c) |
| `test "x" { try expect(a == b); }` | `test "x" { assert(a == b) }` | [testing](#testing) |
| `ReleaseSafe`, `ReleaseFast` | `--release`, `--fast` | [building](#build-test.build) |

```mete
const std := @import("std")
const math := std.math
const mem := std.mem

error E {
	Low
	High(by: i64)
}

fn check(n: i64) -> E!i64 {
	if n < 0 { return E.Low }
	if n > 9 { return E.High(n - 9) }
	n
}

struct List[T] {
	items: [..]T = []

	fn add(mut self, x: own T) { self.items.append(x) }
	fn last(self) -> ?T {
		if len(self.items) == 0 { none } else { self.items[len(self.items) - 1] }
	}
}

fn squares() -> [5]i64 {
	let mut out: [5]i64
	for i in 0..5 { out[i] = i * i }
	out
}

const TABLE := squares()                        // comptime

fn main() {
	print(math.wrapping_add(250 as u8, 10))     // 4
	print(check(3) else 0)                      // 3
	let n := check(12) else |e| {
		print(e)                                // E.High(by: 3)
		-1
	}
	print(n)                                    // -1
	let mut l: List[i64]
	l.add(7)
	if let v := l.last() {
		print(v)                                // 7
	}
	print(TABLE[4])                             // 16
	{
		let mut arena := mem.Arena.new(4096)
		context.allocator = arena               // to the end of this block
		let mut xs: [..]i64
		xs.append(1)
		print(len(xs))                          // 1
	}
	print(300 as u8)                            // 44
}
```

## Mistakes {#from-zig.mistakes}

- `as` between integers never checks: `300 as u8` is 44. Compare with
  `u8.MAX` first where it matters.
- `.{ .x = 1 }` is `T{x: 1}`: the type is always written. A variant is
  `E.Low`, and bare `Low` only inside `match`.
- No `deinit()`: a value frees itself at the end of its owner.
- `&x` gives a raw pointer. To let a function change `x`, its parameter is
  `x: mut T` and the call is `f(x)`.
- `?` after a value is the debug probe.
