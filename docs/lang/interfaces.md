# Interfaces {#interfaces}

Level: intermediate. Read first: [structs](#structs), [generics](#generics).

An interface is a list of function signatures. Any type that has these
functions satisfies the interface: there is nothing to declare on the
type. This page also covers the methods that give a type operators,
`for` iteration and formatting, and the interfaces of the prelude.

| Syntax | Meaning |
|---|---|
| `interface Name { fn f(self) -> T }` | declares an interface |
| `@implements(T, I)` | compile-time check that `T` satisfies `I` |
| `[T: I]` | `I` as a constraint: static calls |
| `s: I` | `I` as a type: a view, dynamic calls |
| `mem.Box[I]` | an owned interface value on the heap |
| `Self` | inside an interface: the type that satisfies it |

## Declaring an interface {#interfaces.declare}

`interface` is the only keyword. A type satisfies an interface by having
its functions; there is no `impl` and no `implements`.
`@implements(T, I)` is an optional compile-time check, useful in library
code: it makes the compiler check the type where it is written.

```mete
const math := @import("std").math

interface Shape {
	fn area(self) -> f64
	fn name(self) -> str
}

struct Circle {
	r: f64

	fn area(self) -> f64 { math.PI * self.r ** 2 }
	fn name(self) -> str { "circle" }
}

struct Rect {
	w: f64
	h: f64

	fn area(self) -> f64 { self.w * self.h }
	fn name(self) -> str { "rect" }
}

const _ := @implements(Circle, Shape)

fn main() {
	print(Rect{w: 2.0, h: 3.0}.name())      // rect
}
```

Inside an interface, `Self` means "the type that satisfies it", as in
`fn cmp(self, other: Self) -> Order`.

An interface cannot be implemented for a type you did not declare
(a rule of methods): wrap the type in your own struct instead.

## Static and dynamic use {#interfaces.use}

The same interface has two uses:

| Written | Use | Cost |
|---|---|---|
| `[T: Shape]` | static, a constraint | one copy of the code per type, direct calls; one type per call |
| `s: Shape` | dynamic, a type | a call through a vtable; types can be mixed |

As a constraint, the code is as fast as hand-written code, but all items
have one type. As a type, the value carries a pointer to its functions (a
vtable) and calls go through it.

```mete
const math := @import("std").math

interface Shape {
	fn area(self) -> f64
	fn name(self) -> str
}

struct Circle {
	r: f64

	fn area(self) -> f64 { math.PI * self.r ** 2 }
	fn name(self) -> str { "circle" }
}

struct Rect {
	w: f64
	h: f64

	fn area(self) -> f64 { self.w * self.h }
	fn name(self) -> str { "rect" }
}

fn total_area[T: Shape](shapes: []T) -> f64 {
	let mut sum := 0.0
	for s in shapes {
		sum += s.area()
	}
	sum
}

fn describe(s: Shape) -> str {
	"{s.name()} with area {s.area():.2}"
}

fn main() {
	let ra := total_area([Rect{w: 2.0, h: 3.0}])
	print(ra)                               // 6.0
	// total_area([Circle{r: 1.0}, Rect{w: 1.0, h: 1.0}])   // ERROR: one T only; for mixed types use the interface as a type
	print(describe(Circle{r: 1.0}))         // circle with area 3.14
	print(describe(Rect{w: 2.0, h: 3.0}))   // rect with area 6.00
}
```

### Interface values are views {#interfaces.view}

An interface value is a view (a pointer and a vtable). A parameter of
interface type makes no copy and no allocation. Like a slice, a view
cannot be stored: `mem.Box[Shape]` owns one on the heap, and the type
shows where memory is allocated. `Box[Circle]` turns into `Box[Shape]`
without copying.

```mete
const mem := @import("std").mem
const math := @import("std").math

interface Shape {
	fn area(self) -> f64
	fn name(self) -> str
}

struct Circle {
	r: f64

	fn area(self) -> f64 { math.PI * self.r ** 2 }
	fn name(self) -> str { "circle" }
}

struct Rect {
	w: f64
	h: f64

	fn area(self) -> f64 { self.w * self.h }
	fn name(self) -> str { "rect" }
}

fn describe(s: Shape) -> str {
	"{s.name()} with area {s.area():.2}"
}

fn main() {
	let mut shapes: [..]mem.Box[Shape]
	shapes.append(mem.Box.new(Circle{r: 1.0}))
	shapes.append(mem.Box.new(Rect{w: 2.0, h: 3.0}))
	for s in shapes {
		print(describe(s.*))
	}
	// let bad: [..]Shape                   // ERROR: an interface is a view; store mem.Box[Shape]
}
```

The program prints `circle with area 3.14` and `rect with area 6.00`.

When the set of types is closed and known in advance, an `enum` with
`match` is simpler and needs no allocation. Interfaces are for open sets:
libraries whose users add their own types.

### Calling `mut self` functions {#interfaces.mut}

`s: Shape` only reads. `w: mut Writer` (as `[]mut T` next to `[]T`) may
call the `mut self` functions too, on the caller's value, which must be a
variable that may change. A box of an interface reached through such a
variable calls them as well (`sinks[i].*.write(..)`).

An interface value satisfies its own interface, so `w` can be passed on
to `fn f[W: Writer](w: mut W)`.

```mete
interface Counter {
	fn bump(mut self)
	fn get(self) -> i64
}

struct Tally {
	n: i64

	fn bump(mut self) { self.n += 1 }
	fn get(self) -> i64 { self.n }
}

fn twice[C: Counter](c: mut C) {
	c.bump()
	c.bump()
}

fn bump_all(c: mut Counter) {
	c.bump()
	twice(c)
}

fn main() {
	let mut t := Tally{n: 0}
	bump_all(t)
	print(t.get())                          // 3
}
```

## Operators are methods {#interfaces.operators}

A type gets an operator by having the method with that name. There is no
other way to define an operator, and no new operators can be made.

| Operator | Method |
|---|---|
| `a + b` | `add(self, other)` |
| `a - b` | `sub(self, other)` |
| `a * b` | `mul(self, other)` |
| `a / b` | `div(self, other)` |
| `a % b` | `rem(self, other)` |
| `a ** b` | `pow(self, other)` |
| `a @ b` | `matmul(self, other)` (matrix multiply) |
| `-a` | `neg(self)` |
| `a == b` | `eq(self, other) -> bool` |
| `a < b`, `<=`, `>`, `>=` | `cmp(self, other) -> Order` |

`+=` and the other compound forms come from the same method.

The left operand chooses the method. Only a built-in number on the left
falls back to the right operand's r-method: `2.0 * v` means
`v.rmul(2.0)`. The r-methods are `radd`, `rsub`, `rmul`, `rdiv` and
`rpow`.

A `format(self) -> str` method (the `Format` interface) says how the
value looks inside `"{...}"` and in `print`.

```mete
struct Complex {
	re: f64
	im: f64

	fn add(self, o: Complex) -> Complex { Complex{re: self.re + o.re, im: self.im + o.im} }
	fn sub(self, o: Complex) -> Complex { Complex{re: self.re - o.re, im: self.im - o.im} }
	fn mul(self, o: Complex) -> Complex {
		Complex{re: self.re * o.re - self.im * o.im, im: self.re * o.im + self.im * o.re}
	}
	fn neg(self) -> Complex { Complex{re: -self.re, im: -self.im} }

	fn format(self) -> str {
		if self.im < 0.0 { "{self.re}-{-self.im}i" } else { "{self.re}+{self.im}i" }
	}
}

struct Vec2 {
	x: f64
	y: f64

	fn add(self, o: Vec2) -> Vec2 { Vec2{x: self.x + o.x, y: self.y + o.y} }
	fn mul(self, k: f64) -> Vec2 { Vec2{x: self.x * k, y: self.y * k} }

	fn cmp(self, o: Vec2) -> Order {
		let a := self.x ** 2 + self.y ** 2
		let b := o.x ** 2 + o.y ** 2
		if a < b { Order.Less } else if a > b { Order.Greater } else { Order.Equal }
	}
}

fn main() {
	let z1 := Complex{re: 1.0, im: 2.0}
	let z2 := Complex{re: 3.0, im: -1.0}
	print(z1 + z2)                          // 4.0+1.0i
	print("z1 * z2 = {z1 * z2}")            // z1 * z2 = 5.0+5.0i
	print(-z1)                              // -1.0-2.0i

	let mut acc := Complex{re: 0.0, im: 0.0}
	acc += z1
	print(acc)                              // 1.0+2.0i

	let v := Vec2{x: 3.0, y: 4.0}
	let w := v * 2.0
	print(w.x)                              // 6.0
	// let w2 := 2.0 * v                    // ERROR: Vec2 has no `rmul(f64)`; add `fn rmul(self, k: f64) -> Vec2`
	print(w > v)                            // true
}
```

Because `>` works on `Vec2`, a generic function constrained on ordering
(such as `max[T]`) accepts `Vec2` too.

`==` without an `eq` method compares field by field. A field whose type
has its own `eq` is compared with it, at any depth. In a map key, a
field's own `hash` counts too.

## Iteration {#interfaces.iteration}

`for x in v` calls `v.next()` until it gives `none`. Any type with
`next(mut self) -> ?T` can be walked. Arrays, slices, maps, ranges and
`str` use the same interface internally.

```mete
struct Fib {
	a: i64 = 0
	b: i64 = 1

	fn next(mut self) -> ?i64 {
		let out := self.a
		self.a, self.b = self.b, self.a + self.b
		out
	}
}

struct Countdown {
	n: i64

	fn next(mut self) -> ?i64 {
		if self.n == 0 {
			return none
		}
		self.n -= 1
		self.n + 1
	}
}

fn main() {
	for n in Countdown{n: 3} {
		print(n)
	}
	let mut sum := 0
	for f in Fib{} {
		if f > 50 {
			break
		}
		sum += f
	}
	print(sum)                              // 88
}
```

The `Countdown` loop prints `3`, `2`, `1`.

The loop has the iterator to itself: a value that moves is moved into it,
one that copies is walked as a copy, and the variable stays as it was. So
`v` needs no `mut`, and to go on after a `break` call `next` yourself, in a
`while`.

A container of your own is not its own iterator: walking would empty it, and
an iterator cannot hold a view of it (a view cannot be a field). Give it one
of these:

| Method | For |
|---|---|
| `fn items(self) -> []T` | items that lie in one array: a view, nothing is copied |
| `fn each(self, f: fn(T))` | any shape: calls `f` for each item, nothing is stored |
| `fn fold[A](self, start: own A, f: fn(own A, T) -> A) -> A` | the same with a result: a closure cannot change what is outside it |
| `fn to_array(self) -> [..]T` | a copy, when the container changes during the walk |

```mete
struct Tree {
	keys: [..]i64 = []
	left: [..]i64 = []          // the index of the left child, -1 for none
	right: [..]i64 = []

	fn add(mut self, key: i64, left: i64, right: i64) -> i64 {
		self.keys.append(key)
		self.left.append(left)
		self.right.append(right)
		len(self.keys) - 1
	}

	// The keys below `at`, in order.
	fn each(self, at: i64, f: fn(i64)) {
		if at < 0 {
			return
		}
		self.each(self.left[at], f)
		f(self.keys[at])
		self.each(self.right[at], f)
	}

	fn items(self) -> []i64 {
		self.keys[..]
	}
}

fn main() {
	let mut t := Tree{}
	let one := t.add(1, -1, -1)
	let three := t.add(3, -1, -1)
	let two := t.add(2, one, three)
	t.each(two, fn(k: i64) { print(k) })
	let mut sum := 0
	for k in t.items() {
		sum += k
	}
	print("sum {sum}")
}
```

It prints `1`, `2`, `3`, `sum 6`.

Where an `Iterator[T]` is expected, a range, an array, a slice, a `str`
(its characters) and a map (its keys) are passed as they are, and walked
as `for` walks them. Nothing is copied: the iterator made of an array is
a view of it, so the array cannot change while it is used.

```mete
fn total[I: Iterator[i64]](it: I) -> i64 {
	let mut sum := 0
	for x in it {
		sum += x
	}
	sum
}

fn main() {
	let xs := [1, 2, 3, 4]
	print(total(0..10))                     // 45
	print(total(xs))                        // 10
	print(total(xs[1..]))                   // 9
}
```

## Prelude interfaces {#interfaces.prelude}

These are always available, with no import:

| Interface | Functions | Used by |
|---|---|---|
| `Format` | `fn format(self) -> str` | `"{x}"`, `print` |
| `Ordered` | `fn cmp(self, other: Self) -> Order` | `<` `<=` `>` `>=`, `sort` |
| `Equal` | `fn eq(self, other: Self) -> bool` | `==` `!=` |
| `Hashable` | `fn hash(self) -> u64` | map keys |
| `Iterator[T]` | `fn next(mut self) -> ?T` | `for x in` |
| `Allocator` | `fn alloc(mut self, size: usize, align: usize) -> ?[]mut u8`, `fn free(mut self, mem: []mut u8)` | `context.allocator` |
| `Add`, `Sub`, `Mul`, `Div`, `Rem`, `Pow`, `Neg` | the operator methods | operators |

`enum Order { Less, Equal, Greater }` is in the prelude too. `Number`,
`Integer` and `Float` are satisfied by the built-in numeric types only.

Built-in types already satisfy what they should: `i64` is `Ordered`,
`Hashable`, `Format`, `Add[i64, i64]`, `Number`, and so on. A type that
satisfies one of the interfaces in the table without writing the function has
it all the same: `5.cmp(6)`, `p.eq(q)`, `x.add(y)` of two numbers. A tuple is `Equal`, `Ordered`
and `Hashable` when every part is, compared part by part from the left.
Structs whose fields are all `Equal`, `Hashable` or `Format` get those
automatically, field by field.

```mete
fn sum[T: Add[T, T]](a: T, b: T) -> T { a.add(b) }

fn main() {
	print(sum(2, 3))                        // 5
	print(5.cmp(6))                         // Order.Less
	print((1, "b") < (1, "c"))              // true
	let mut rows: [..](i64, str)
	rows.append((2, "x"))
	rows.append((1, "y"))
	rows.sort()
	print(rows[0])                          // (1, "y")
	let mut grid: map[(i64, i64)]str
	grid[(0, 1)] = "a"
	print(grid[(0, 1)])                     // a
}
```

## Edge cases {#interfaces.edges}

```mete
const mem := @import("std").mem

interface Shape {
	fn area(self) -> f64
}

struct Square {
	side: f64

	fn area(self) -> f64 { self.side * self.side }
	fn mul(self, k: f64) -> Square { Square{side: self.side * k} }
	fn rmul(self, k: f64) -> Square { self.mul(k) }         // `k * square`
	fn cmp(self, o: Square) -> Order { self.side.cmp(o.side) }
	fn format(self) -> str { "[{self.side}]" }
}

struct Countdown {
	n: i64

	fn next(mut self) -> ?i64 {
		if self.n == 0 { return none }
		self.n -= 1
		self.n + 1
	}
}

const _ := @implements(Square, Shape)           // says it, and is checked

fn total(shapes: []mem.Box[Shape]) -> f64 {
	let mut sum := 0.0
	for s in shapes { sum += s.area() }
	sum
}

fn main() {
	let a := Square{side: 2.0}
	print(2.0 * a)                              // [4.0]
	print(a < a * 3.0)                          // true
	let mut b := a
	b *= 2.0                                    // comes with `mul`
	print("{b}")                                // [4.0]
	let mut xs := [..][b, a]
	xs.sort()                                   // comes with `cmp`
	print(xs)                                   // [[2.0], [4.0]]
	for n in Countdown{n: 2} { print(n) }       // 1
	let shapes: [..]mem.Box[Shape] = [mem.Box.new(a), mem.Box.new(b)]
	print(total(shapes))                        // 20.0
}
```

## Not here {#interfaces.not}

| Looked for | In Mete |
|---|---|
| `impl Shape for Square`, `implements` | nothing to write: the methods make it fit; `@implements` checks it |
| a function with a body in an interface | a generic function beside it |
| fields in an interface | a method that gives the value |
| an interface built of others | `[T: A + B]`, or the functions written out |
| the type behind an interface value (`x.(T)`, `instanceof`) | an `enum`, where `match` tells |
| `[..]Shape` | `[..]mem.Box[Shape]` |
| operators of an own sign | the fixed names: `add`, `mul`, `eq`, `cmp`, `index` … |
