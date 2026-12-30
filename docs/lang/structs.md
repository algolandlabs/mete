# Structs {#structs}

Level: beginner. Read first: [functions](#functions).

A struct groups named fields. It is the one construct for data: there is
no `impl`, no `class` and no inheritance. The data and the functions that
work on it live in one block.

| Syntax | Meaning |
|---|---|
| `struct Name { x: f64 }` | a struct with a field |
| `tol: f64 = 1e-9` | a field with a default value |
| `Name{x: 1.0}` | a struct literal |
| `v.x`, `v.x = 1.0` | read and change a field |
| `fn f(self)` | a method that reads the struct: `v.f()` |
| `fn f(mut self)` | a method that changes the struct: `v.f()` on a `let mut` value |
| `fn f(…)` | a function on the type: `Name.f()` |
| `const C := …` | a constant on the type: `Name.C` |

## Declaring a struct {#structs.declare}

Fields are written like typed `let`s, one per line. A field may hold any
type, including arrays, maps and other structs.

A field can have a default value, written like a parameter default. The
compiler computes it, as it does a `const`: `60 * 60`, a constant or a
call of a function are all fine, a global or anything known only at run
time is not. Every value has its own copy, so a default array that one
value changes stays as it was for the others.

Items inside `{}` are separated by newlines, or by commas when they share
a line. A trailing comma is always allowed. The same rule holds for field
declarations and struct literals.

```mete
struct Point {
	x: f64
	y: f64
}

struct Config {
	name: str
	tol: f64 = 1e-9
	max_iter: i64 = 100
	verbose: bool = false
	timeout: i64 = 60 * SECOND  // computed by the compiler
}

const SECOND := 1000

fn main() {
	let c := Config{name: "fast"}
	print(c.max_iter)           // 100
	print(c.timeout)            // 60000
	print(c.verbose)            // false
	let c2 := Config{name: "precise", tol: 1e-12, verbose: true}
	print(c2.verbose)           // true
	let p := Point{x: 1.0, y: 2.0,}
	print(p.y)                  // 2.0
}
```

## Struct literals {#structs.literals}

`Type{field: value, …}` builds a value. It has the same `name: value`
shape as named arguments and map literals. Fields can come in any order.
Every field without a default must be given, and no other field may be.

```mete
struct Point {
	x: f64
	y: f64
}

fn main() {
	let p := Point{x: 1.0, y: 2.0}
	let q := Point{y: 2.0, x: 1.0}
	print(p == q)               // true
	// let bad := Point{x: 1.0}             // ERROR: missing field `y`
	// let bad := Point{x: 1.0, y: 2.0, z: 3.0}  // ERROR: no field `z`
}
```

## Fields {#structs.fields}

`v.x` reads a field. A field can be changed only through a `let mut`
value, and that includes nested fields (`ball.vel.x = 0.0`).

Structs are values: assignment copies. `==` compares every field.

```mete
struct Point {
	x: f64
	y: f64
}

fn main() {
	let p := Point{x: 1.0, y: 2.0}
	print(p.x)                  // 1.0
	// p.x = 5.0                            // ERROR: `p` is immutable

	let mut m := Point{x: 0.0, y: 0.0}
	m.x = 5.0
	let mut copy := m
	copy.y = 9.0
	print(m.y)                  // 0.0
	print(copy.y)               // 9.0
}
```

## Methods and functions {#structs.methods}

A struct is also a namespace: functions and constants declared inside it
belong to it.

`self` is always written. `self` is read-only. `mut self` may change the
struct, and can only be called on a `let mut` value; this is the same
rule as `[]T` and `[]mut T`. Methods can call other methods.

A function without `self` is called on the type: `Vec2.new(…)`. There are
no constructors; `new` is only a naming convention. A constant inside the
struct is read the same way: `Vec2.ZERO`.

```mete
struct Vec2 {
	x: f64
	y: f64

	const ZERO := Vec2{x: 0.0, y: 0.0}

	fn new(x: f64, y: f64) -> Vec2 {
		Vec2{x: x, y: y}
	}

	fn len(self) -> f64 {
		(self.x ** 2 + self.y ** 2) ** 0.5
	}

	fn add(self, other: Vec2) -> Vec2 {
		Vec2{x: self.x + other.x, y: self.y + other.y}
	}

	fn scaled(self, k: f64) -> Vec2 {
		Vec2{x: self.x * k, y: self.y * k}
	}

	fn scale(mut self, k: f64) {
		self.x *= k
		self.y *= k
	}

	fn normalize(mut self) {
		let l := self.len()
		if l > 0.0 {
			self.scale(1.0 / l)
		}
	}
}

fn main() {
	let a := Vec2.new(3.0, 4.0)
	print(a.len())              // 5.0
	print(a.add(Vec2{x: 1.0, y: 1.0}))  // Vec2{x: 4.0, y: 5.0}
	print(a.scaled(0.5))        // Vec2{x: 1.5, y: 2.0}
	print(a)                    // Vec2{x: 3.0, y: 4.0}
	print(Vec2.ZERO)            // Vec2{x: 0.0, y: 0.0}

	let mut v := Vec2.new(3.0, 4.0)
	v.scale(2.0)
	print(v)                    // Vec2{x: 6.0, y: 8.0}
	v.normalize()
	print(v.len())              // 1.0
	// a.scale(2.0)                         // ERROR: `a` is immutable, `scale` needs `mut self`
}
```

Methods can only be declared inside the struct. Code cannot add methods
to a type it did not declare (`str`, `i64`, a library struct); write a
normal function instead, `count_vowels(s)`.

### Arguments that change the receiver {#structs.receiver-args}

An argument may not change the value a `self` method is called on, nor a
part of it, nor what holds it: the method would read the value from
before the change or after it. Compute the argument first. A `mut self`
method is given the place itself, so its arguments may change it; another
field may change too.

```mete
struct Graph {
	nodes: [..]i64

	fn count(self, k: i64) -> i64 {
		len(self.nodes) * 10 + k
	}

	fn grow(mut self) -> i64 {
		self.nodes.append(1)
		len(self.nodes)
	}
}

fn main() {
	let mut g := Graph{nodes: [5]}
	// print(g.count(g.grow()))    // ERROR: cannot change `g` in an argument of `count`, which reads it
	let k := g.grow()
	print(g.count(k))              // 22
}
```

### One namespace {#structs.namespace}

A struct has one namespace: a field, a function and a constant of the
struct cannot share a name, since `p.abbr` could not mean both. An
accessor takes another name (`fn get_abbr`, or the field `abbr_`).

```mete
struct Lang {
	abbr: str
	// fn abbr(self) -> str { self.abbr }   // ERROR: `abbr` is already a field

	fn get_abbr(self) -> str {
		self.abbr
	}
}

fn main() {
	let l := Lang{abbr: "uz"}
	print(l.get_abbr())         // uz
}
```

## Nested structs {#structs.nested}

A struct can hold other structs, arrays and maps.

```mete
struct Vec2 {
	x: f64
	y: f64

	fn len(self) -> f64 {
		(self.x ** 2 + self.y ** 2) ** 0.5
	}

	fn add(self, other: Vec2) -> Vec2 {
		Vec2{x: self.x + other.x, y: self.y + other.y}
	}

	fn scaled(self, k: f64) -> Vec2 {
		Vec2{x: self.x * k, y: self.y * k}
	}
}

struct Particle {
	pos: Vec2
	vel: Vec2
	mass: f64 = 1.0

	fn step(mut self, dt: f64) {
		self.pos = self.pos.add(self.vel.scaled(dt))
	}

	fn energy(self) -> f64 {
		0.5 * self.mass * self.vel.len() ** 2
	}
}

struct Dataset {
	name: str
	values: [..]f64
	meta: map[str]str

	fn mean(self) -> f64 {
		let mut total := 0.0
		for v in self.values {
			total += v
		}
		total / len(self.values) as f64
	}
}

fn main() {
	let mut ball := Particle{
		pos: Vec2{x: 0.0, y: 0.0},
		vel: Vec2{x: 2.0, y: 0.0},
	}
	for _ in 0..10 {
		ball.step(0.1)
	}
	print(ball.pos.x)           // 1.9999999999999998
	print(ball.energy())        // 2.0
	ball.vel.x = 0.0
	print(ball.vel.x)           // 0.0

	let ds := Dataset{
		name: "temps",
		values: [..][20.5, 21.0, 19.5],
		meta: {"unit": "C"},
	}
	print(ds.mean() > 20.33 and ds.mean() < 20.34)  // true
}
```

`ball.pos.x` is `1.9999999999999998`, not `2.0`: `0.1` is not exact in
binary.

## Edge cases {#structs.edges}

```mete
struct Size {
	w: i64 = 1
	h: i64 = 1
}

struct Box {
	name: str
	size: Size = Size{}

	fn wider(self, by: i64) -> Box {
		let mut b := self                       // a copy: all its fields copy
		b.size.w += by
		b
	}
}

struct List {
	items: [..]i64 = []
}

fn main() {
	let a := Box{name: "a"}
	let b := a.wider(2)
	print("{a.size.w} {b.size.w}")              // 1 3
	print(a == Box{name: "a"})                  // true
	print(a)                                    // Box{name: "a", size: Size{w: 1, h: 1}}
	let xs := List{items: [1]}
	let ys := xs.clone()                        // it holds a list: `=` would move it
	print(len(xs.items) + len(ys.items))        // 2
	let mut c := a
	c.size = Size{h: 5}                         // a field by itself, the rest of `Size` by default
	print("{c.size.w} {c.size.h} {a.size.h}")   // 1 5 1
}
```

## Not here {#structs.not}

| Looked for | In Mete |
|---|---|
| a class that extends another | a field that holds it, an [interface](#interfaces), or an [enum](#enums) |
| a constructor that always runs | `fn new(...)` by custom; a private field makes it the only way from outside |
| `{ ...a, x: 1 }` | `let mut b := a`, `b.x = 1` |
| properties (`get`, `set`) | a method |
| methods added to a type elsewhere (`impl` for `str`) | a function |
| `static` fields | a `const` in the struct, a top-level `let` |
| anonymous structs | a tuple `(a, b)`, or a small struct |

## Related rules {#structs.related}

- Interfaces are satisfied automatically, Go style: a struct that has the
  right methods fits the interface; nothing is declared.
- Visibility (`pub`) comes with modules. Inside one file everything is
  visible.
- Operators: a method named `add`, `mul`, … gives the struct that
  operator (`a + b` for `Vec2`).
- A `?` probe on a struct prints, in `--dev`, every field:
  `ball → Particle{pos: Vec2{…}, vel: Vec2{…}, mass: 1.0} (Particle)`. A type's own
  [`probe`](variables.md#variables.probe) takes the place of its fields.
