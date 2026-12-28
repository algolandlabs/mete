# Coming from Go {#from-go}

Interfaces fit by themselves, as in Go, and concurrency has channels and
light tasks. There is no garbage collector and no `nil`: a value has one
owner, and "nothing" is written in the type (`?T`).

| Go | Mete | More |
|---|---|---|
| `x := 5` | `let x := 5`; to change it `let mut x := 5` | [variables](#variables) |
| `var x int` | `let mut x: i64` (zero) | [variables](#variables) |
| overflow goes round | it panics; `math.wrapping_add` to go round | [std.math](#std-math) |
| `fmt.Sprintf("%.2f %5d", x, n)` | `"{x:.2} {n:5}"` | [std.fmt](#std-fmt) |
| `v, err := f(); if err != nil { return err }` | `let v := try f()` | [errors](#errors) |
| `errors.Is(err, ErrX)` | `match`, or `else \|e\| { if e == … }` | [errors](#errors) |
| `errors.New("odd")` | a declared error: `error HalfError { Odd }`, `return HalfError.Odd` | [errors](#errors) |
| `nil` | `none`, only in a `?T` | [optionals](#guide.errors) |
| `v, ok := m[k]` | `if let v := m.get(k)`, `k in m` | [maps](#map) |
| `m[k]` of a missing key is zero | it panics: `m.get(k, default: 0)` | [maps](#map) |
| `for i, x := range xs` | `for i, x in xs` | [control flow](#control) |
| `for { }`, `for cond { }` | `while true { }`, `while cond { }` | [control flow](#control) |
| `switch` | `match`: all cases covered | [control flow](#control) |
| `[]T`, `append(xs, x)` | `[..]T`, `xs.append(x)`; `[]T` is a view | [types](#guide.types) |
| `func (p *T) M()` | `fn m(mut self)` inside the struct | [structs](#structs) |
| `struct { Base }` embedding | a field, and its methods called through it | [structs](#structs) |
| `interface{ Area() float64 }` | `interface Shape { fn area(self) -> f64 }` | [interfaces](#interfaces) |
| `any`, type switch | an `enum` with data and `match` | [enums](#enums) |
| `func Max[T cmp.Ordered]` | `fn max[T: Ordered]` | [generics](#generics) |
| `go f()`, `sync.WaitGroup` | `task.spawn(f)`, `task.scope` | [std.task](#std-task) |
| `make(chan int, 4)`, `ch <- v`, `<-ch` | `task.Channel[i64].new(capacity: 4)`, `send`, `recv` | [concurrency](#concurrency) |
| `defer` (end of the function) | `defer` (end of the block) | [errors](#errors) |
| `panic` / `recover` | `panic`; only the end of a task catches it | [concurrency](#concurrency) |
| capital letter exports | `pub` | [modules](#modules.pub) |
| `func TestX(t *testing.T)` | `test "x" { assert(…) }` | [testing](#testing) |

```mete
const std := @import("std")
const task := std.task
const math := std.math

interface Shape {
	fn area(self) -> f64
}

struct Square {
	side: f64

	fn area(self) -> f64 { self.side * self.side }
	fn grow(mut self, k: f64) { self.side *= k }
}

fn show(s: Shape) {
	print("{s.area():.1}")                      // 9.0
}

error HalfError {
	Odd
}

fn half(n: i64) -> !i64 {
	if n % 2 != 0 {
		return HalfError.Odd
	}
	n / 2
}

fn quarter(n: i64) -> !i64 {
	let h := try half(n)                        // if err != nil { return err }
	try half(h)
}

fn main() {
	let mut s := Square{side: 1.5}
	s.grow(2.0)
	show(s)                                     // `Square` never names `Shape`

	print(quarter(12) else 0)                   // 3
	let ages := {"ali": 30}
	if let a := ages.get("ali") {
		print(a)                                // 30
	}
	print(ages.get("vali", default: 0))         // 0

	let ch := task.Channel[i64].new(capacity: 4)
	let out := ch.clone()
	let h := task.spawn(fn() {
		for i in 0..3 {
			out.send(i * i)
		}
		out.close()
	})
	for v in ch {
		print(v)                                // 4
	}
	h.join() else { print("panicked") }
	print(math.wrapping_add(250 as u8, 10))     // 4
}
```

## Mistakes {#from-go.mistakes}

- An error cannot be left out: `save(p)` alone does not compile. `try`,
  `else`, or `let _ := save(p)`.
- `b := a` of a slice shared its items; here an array moves to `b`, and
  `a.clone()` makes a second one.
- A closure given to a task takes what it uses: clone a channel's or a
  shared value's handle first.
- `i++` is `i += 1`; `a + b` of strings is `"{a}{b}"`.
- `defer` runs at the end of the nearest block, also inside a loop.
