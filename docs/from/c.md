# Coming from C {#from-c}

The machine is as near as in C, C headers are read as they are, and most
of what `malloc`, `NULL` and buffer lengths were for is done by the types.

| C | Mete | More |
|---|---|---|
| `int x = 5;`, `const int x = 5;` | `let mut x: i32 = 5`, `let x: i32 = 5` | [variables](#variables) |
| `int`, `unsigned char`, `size_t`, `double` | `i32`, `u8`, `usize`, `f64`; plain numbers are `i64` | [types](#guide.types) |
| unsigned overflow goes round | it panics; `math.wrapping_add` | [std.math](#std-math) |
| `(int)x`, silent conversions | `x as i32`, always written | [operators](#operators) |
| `printf("%.2f %5d\n", x, n)` | `print("{x:.2} {n:5}")` | [std.fmt](#std-fmt) |
| `return -1;`, `errno` | `-> E!T`, `try`, `else` | [errors](#errors) |
| `NULL` | `none`, only in a `?T` | [optionals](#guide.errors) |
| `for (int i = 0; i < n; i++)` | `for i in 0..n`; `for i := 0; i < n; i += 2` | [control flow](#control) |
| `do { } while (c);` | `while true { …; if not c { break } }` | [control flow](#control) |
| `switch` with fallthrough | `match`, several values in an arm | [control flow](#control) |
| `goto out;` for cleaning up | `defer`, destructors | [errors](#errors) |
| `T *p, size_t n` | `[]T`: it knows its length | [arrays](#guide.collections) |
| `malloc`, `realloc`, `free` | `[..]T`, `mem.Box[T]` | [memory](#memory) |
| `char *`, `strcmp`, `strcat` | `str`, `==`, `"{a}{b}"` | [strings](#guide.strings) |
| `void f(struct s *p)` | `fn f(p: mut S)`; read only: `p: S` | [memory](#memory) |
| `union` with a tag | `enum` with data | [enums](#enums) |
| `#define MAX 10`, `#ifdef` | `const MAX := 10`; `if` on `@import("builtin")` | [profiles](#profiles.builtin) |
| macros, `void *` code for any type | `fn f[T](…)` | [generics](#generics) |
| `#include "a.h"`, `static` | `@import("a.mete")`; private unless `pub` | [modules](#modules) |
| `!x`, `a && b`, `a \|\| b` | `not x`, `a and b`, `a or b` | [operators](#operators) |
| `c ? a : b` | `if c { a } else { b }` | [control flow](#control) |

```mete
const std := @import("std")
const math := std.math

const MAX := 10

struct Point {
	x: i32
	y: i32
}

error OpenError {
	TooMany(n: i64)
}

fn move_right(p: mut Point, by: i32) {          // struct point *p
	p.x += by
}

fn sum(xs: []i64) -> i64 {                      // const long *xs, size_t n
	let mut s := 0
	for x in xs { s += x }
	s
}

fn squares(n: i64) -> OpenError![..]i64 {       // malloc, and -1 when it fails
	if n > MAX { return OpenError.TooMany(n) }
	let mut out: [..]i64
	for i in 0..n { out.append(i * i) }
	out                                         // the caller owns it, nobody calls free
}

fn main() {
	let mut p := Point{x: 1, y: 2}
	move_right(p, 4)                            // no `&`
	print(p.x)                                  // 5
	let xs := squares(4) else { return }
	print(sum(xs))                              // 14
	print(sum(xs[1..3]))                        // 5
	let bad := squares(11) else |e| {
		print(e)                                // OpenError.TooMany(n: 11)
		[..][0]
	}
	print(len(bad))                             // 1
	print(math.wrapping_add(4294967295 as u32, 1))       // 0
	let name := "Ali"
	print("{name}: {if name == "Ali" { 1 } else { 0 }}") // Ali: 1
	let flags: u32 = 0x5
	print(flags & 4 != 0)                       // true
	let raw := &p
	print(raw.y)                                // 2
}
```

## Mistakes {#from-c.mistakes}

- `if (n)` and `if (p)` do not compile: `if n != 0`, `if let v := p`.
- `&` binds tighter than `==` here: `flags & 4 != 0` is what it looks like.
- `x = y = 0` and `if (x = 5)`: an assignment has no value.
- `len(s)` of a `str` is known, there is no zero byte at the end:
  `s.c_str()` makes one for C.
- An index out of its array is a panic with a place, not a silent write.
- A local array may be returned: it is a value.
