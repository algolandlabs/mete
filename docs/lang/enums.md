# Enums {#enums}

Level: beginner. Read first: [structs](#structs), [match](#control.match).

One keyword, `enum`, makes both plain enums and tagged unions. A variant
either has no data (`Quit`) or a list of fields (`Move(dx: i64, dy: i64)`).

## Plain enums {#enums.plain}

A plain enum is a type with a fixed set of named values. Items inside
`{}` are separated by newlines, or by commas when they share a line; a
trailing comma is always allowed. This rule is the same for struct
fields, enum variants and all literals.

Outside `match`, a variant is written with the type name: `Color.Red`.
Inside a `match` arm the type is known, so the variant is written bare.
Enum values compare with `==`.

```mete
enum Color {
	Red
	Green
	Blue
}

enum Axis { X, Y, Z }

fn main() {
	let c := Color.Red
	let mut d: Color = Color.Green
	d = Color.Blue
	print(c == Color.Red)       // true
	print(d == Color.Red)       // false
	let name := match c {
		Red => "red"
		Green => "green"
		Blue => "blue"
	}
	print(name)                 // red
	print(Axis.Y == Axis.Y)     // true
}
```

### Exhaustive match {#enums.exhaustive}

A `match` handles every variant, or has a `_` arm. Adding a variant to
the enum makes every `match` that misses it a compile error.

```mete
enum Color {
	Red
	Green
	Blue
	Yellow
}

fn main() {
	let c := Color.Red
	print(match c {
		Red => "red"
		Green => "green"
		Blue => "blue"
		_ => "other"
	})                          // red
	// let n := match c { Red => 1, Green => 2, Blue => 3 }   // ERROR: match not exhaustive: missing `Yellow`
}
```

## Backing values {#enums.backing}

`enum Name: u8 { ... }` sets the backing integer type and allows explicit
values. Backing values are for C interop, file formats and hardware
registers. Only plain enums (no data) can have a backing type. Without
explicit values, variants count from 0.

Enum to integer is `as`. Integer to enum is `Type.from(n)`, which can
fail: it gives `?Type`, `none` when no variant has that value. `as` does
not convert an integer to an enum.

```mete
enum Color {
	Red
	Green
	Blue
}

enum Status: u8 {
	Ok = 0
	NotFound = 4
	Busy = 7
}

fn main() {
	print(Status.NotFound as u8)            // 4
	print(Color.Blue as i64)                // 2
	print(Status.from(7) == Status.Busy)    // true
	print(Status.from(5) == none)           // true
	// let bad := 7 as Status               // ERROR: use Status.from(7)
}
```

## Variants with data {#enums.data}

Each variant can carry its own fields. A value holds exactly one variant
at a time: a tagged union. Construction takes the fields by position,
like required function parameters: `Shape.Rect(2.0, 3.0)`. The field
names of the declaration are documentation; they show up in `?` output
and in error messages.

Written without its fields, a variant with data is the function that
builds it: `Shape.Rect` is a `fn(f64, f64) -> Shape`. Pass it where a
function is wanted, as Rust and Elm do with their constructors. A field
that moves is an `own` parameter: with `Days(d: [..]i64)`, `Msg.Days` is a
`fn(own [..]i64) -> Msg`. Where a function taking its argument `own` is
wanted, any variant is one (`Msg.Name` for a generic `fn(own T) -> Msg`):

```mete
enum Msg {
	Name(s: str)
	Age(n: i64)
}

fn on_input(f: fn(str) -> Msg) -> Msg {
	f("Ali")
}

fn main() {
	print(on_input(Msg.Name) == Msg.Name("Ali"))    // true
	let age := Msg.Age
	print(age(20) == Msg.Age(20))                     // true
	// let m: Msg = Msg.Name                          // ERROR: a `fn(str) -> Msg`
}
```

A data enum's size is its largest variant plus a small tag. Values live
inline (on the stack, inside arrays): no allocation. An array of enums
can hold a different variant in every item.

Enums are namespaces too, like structs: they can hold methods.

```mete
enum Shape {
	Circle(r: f64)
	Rect(w: f64, h: f64)
	Triangle(a: f64, b: f64, c: f64)
	Empty

	fn area(self) -> f64 {
		match self {
			Circle(r) => 3.0 * r ** 2
			Rect(w, h) => w * h
			Triangle(a, b, c) => {
				let s := (a + b + c) / 2.0
				(s * (s - a) * (s - b) * (s - c)) ** 0.5
			}
			Empty => 0.0
		}
	}

	fn is_round(self) -> bool {
		match self {
			Circle(_) => true
			_ => false
		}
	}
}

fn main() {
	let s1 := Shape.Circle(1.0)
	let s2 := Shape.Rect(2.0, 3.0)
	let s3 := Shape.Triangle(3.0, 4.0, 5.0)
	let s4 := Shape.Empty
	print(s2.area())            // 6.0
	print(s3.area())            // 6.0
	print(s1.is_round())        // true
	let mut total := 0.0
	for s in [s1, s2, s3, s4] {
		total += s.area()
	}
	print(total)                // 15.0
	// let w := s2.w            // ERROR: `Shape` has no field `w`, use `match`
}
```

## Matching variants {#enums.match}

The fields are reachable only through `match` (or `if let`): only there
does the compiler know which variant is inside. `match` binds the fields
by position: `Rect(w, h)`. `_` skips a field. Several variants may share
one arm, separated by commas; such an arm binds no names.

```mete
enum Shape {
	Circle(r: f64)
	Rect(w: f64, h: f64)
	Triangle(a: f64, b: f64, c: f64)
	Empty
}

fn main() {
	let s2 := Shape.Rect(2.0, 3.0)
	match s2 {
		Rect(w, h) => print("rect {w} x {h}")     // rect 2.0 x 3.0
		Circle(r) => print("circle {r}")
		_ => print("something else")
	}
	match Shape.Triangle(3.0, 4.0, 5.0) {
		Triangle(a, _, _) => print("first side {a}")   // first side 3.0
		_ => {}
	}
	let flat := match Shape.Empty {
		Rect(_, _), Triangle(_, _, _) => "polygon"
		Circle(_) => "round"
		Empty => "nothing"
	}
	print(flat)                 // nothing
}
```

To check one variant without a full `match`, use `if let`. The same
`if let` also unwraps optionals and errors.

```mete
enum Shape {
	Circle(r: f64)
	Empty
}

fn main() {
	let s := Shape.Circle(2.0)
	if let Circle(r) := s {
		print(r)                // 2.0
	}
}
```

### Binding in place {#enums.match-mut}

`mut name` binds a field in place, so the arm changes the matched value.
The matched value is a variable, or a field of one, that may change.
While such an arm runs, the matched value itself cannot be assigned or
moved, and the bound name cannot leave the arm.

The matched value may also be an item of an array or a value of a map,
when its index or key is a constant or a variable without `mut`: it
names the same item for the whole arm. The array or map cannot be
changed in such an arm. The item is looked up as always: an index out of
bounds or a missing key panics.

```mete
enum Slot {
	Full(n: i64)
	Empty
}

enum Value {
	Array(items: [..]i64)
	Nothing
}

fn main() {
	let mut v := Value.Array([..][1])
	match v {
		Array(mut items) => items.append(2)
		_ => {}
	}
	if let Array(items) := v {
		print(items)            // [1, 2]
	}

	let mut slots := [Slot.Full(1), Slot.Empty]
	let i := 0
	match slots[i] {
		Full(mut n) => n += 1
		Empty => {}
	}
	if let Full(n) := slots[0] {
		print(n)                // 2
	}

	let mut by_name := {"a": Slot.Full(5)}
	if let Full(mut n) := by_name["a"] {
		n = 0
	}
	if let Full(n) := by_name["a"] {
		print(n)                // 0
	}
}
```

## Enums in practice {#enums.commands}

A common use is messages, events and commands: one enum, one `match`.

```mete
enum Command {
	Move(dx: i64, dy: i64)
	Say(text: str)
	Quit
}

struct Robot {
	x: i64
	y: i64

	fn run(mut self, cmd: Command) -> bool {
		match cmd {
			Move(dx, dy) => {
				self.x += dx
				self.y += dy
			}
			Say(text) => print("robot: {text}")     // robot: hello
			Quit => return false
		}
		true
	}
}

fn main() {
	let mut bot := Robot{x: 0, y: 0}
	let script := [
		Command.Move(2, 3),
		Command.Say("hello"),
		Command.Move(-1, 0),
		Command.Quit,
	]
	for cmd in script {
		if not bot.run(cmd) {
			break
		}
	}
	print("{bot.x} {bot.y}")    // 1 3
}
```

## Edge cases {#enums.edges}

```mete
const mem := @import("std").mem

enum Level: u8 { Low = 1, Mid, High = 9 }           // `Mid` is 2

enum Expr {
	Num(n: i64)
	Add(a: mem.Box[Expr], b: mem.Box[Expr])         // a type that holds itself needs a box

	fn eval(self) -> i64 {
		match self {
			Num(n) => n
			Add(a, b) => a.eval() + b.eval()
		}
	}
}

enum Msg { Quit, Text(s: str), Move(x: i64, y: i64) }

fn main() {
	print(Level.Mid as u8)                          // 2
	print(Level.from(7))                            // none
	print(Level.Low == Level.Low)                   // true
	print(Msg.Move(1, 2) == Msg.Move(1, 3))         // false
	print(Msg.Text("a"))                            // Msg.Text(s: "a")
	let e := Expr.Add(mem.Box.new(Expr.Num(2)), mem.Box.new(Expr.Num(3)))
	print(e.eval())                                 // 5
	let m := Msg.Text("hi")
	if let Text(s) := m { print(s) }                // hi
	let short := match m { Quit, Text(_) => true, Move(_, _) => false }
	print(short)                                    // true
}
```

## Not here {#enums.not}

| Looked for | In Mete |
|---|---|
| a bare `Red` outside `match` | `Color.Red` |
| flags joined with `\|` | an integer with `const`s, or [`std.collections` sets](#std-collections) |
| a list of all variants | `@typeInfo(Color).variants`, while compiling |
| the variant's name as a text | `"{c}"` gives `Color.Red` |
| `Color(2)` from a number | `Color.from(2)`, a `?Color` |
| a `union` without a tag | an `enum`; C's own in [C interop](#c) |
| patterns inside patterns | an `if let` or `match` in the arm |
