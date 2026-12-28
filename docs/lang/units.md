# Units of measure {#units}

Level: advanced. Read first: [generics](#generics), [operators as methods](#interfaces.operators).

`std.units` makes units part of the type. Mixing up metres and seconds is
a compile error, and the running program is exactly as fast as plain
`f64`: a quantity is one `f64` inside, and every check happens in the
compiler.

There is no new syntax. Units are built from generics with value
parameters, operators and r-methods, and compile-time constants
([below](#units.how)).

## Quantities {#units.quantity}

A quantity is `number * unit`. Units are constants of `std.units` (`u.m`,
`u.km`, `u.s`, `u.h`, `u.kg`, `u.kPa`, `u.mile`, `u.N`, `u.J`, …), so
`u.km / u.h` is computed by the compiler. Values are stored in SI base
units: `42.195 * u.km` holds 42195 m.

Units combine with `*`, `/` and `**`. Named quantity types (`u.Length`,
`u.Time`, `u.Mass`, `u.Velocity`, `u.Acceleration`, `u.Force`,
`u.Energy`, …) put the physics in function signatures. A quantity prints
in SI units, with the unit's symbol.

```mete
const u := @import("std").units

fn speed(d: u.Length, t: u.Time) -> u.Velocity {
	d / t                           // m / s: the type checks out
}

fn kinetic_energy(m: u.Mass, v: u.Velocity) -> u.Energy {
	0.5 * m * v * v                 // kg·m²/s² = J
}

fn main() {
	let d := 100.0 * u.m
	let t := 9.58 * u.s
	let m := 94.0 * u.kg
	print(42.195 * u.km)            // 42195.0 m
	print(1.0 * u.h)                // 3600.0 s
	print(9.81 * u.m / u.s ** 2)    // 9.81 m/s²
	print(101.325 * u.kPa)          // 101325.0 Pa

	let v := speed(d, t)
	print(v)                        // 10.438413361169102 m/s
	print(kinetic_energy(m, v))     // 5121.142254435781 J
}
```

## Checked at compile time {#units.checks}

These are compile errors:

- `+`, `-`, `<`, `==` and the other comparisons between different
  dimensions, or between a quantity and a plain number;
- passing or returning the wrong quantity;
- `.in()` with a unit of another dimension.

Nothing is checked at runtime, because nothing needs to be.

Between units of the same dimension nothing needs doing: they are
converted automatically (both are stored in SI units).

```mete
const u := @import("std").units

fn speed(d: u.Length, t: u.Time) -> u.Velocity {
	d / t
}

fn main() {
	let d := 100.0 * u.m
	let t := 9.58 * u.s
	let m := 94.0 * u.kg
	let marathon := 42.195 * u.km
	let v := speed(d, t)

	print(d + marathon)             // 42295.0 m
	// let bad := d + t             // ERROR: cannot add m and s
	// let bad := speed(t, d)       // ERROR: argument 1: expected Length (m), found Time (s)
	// let bad: u.Force = m * v     // ERROR: expected N (kg·m/s²), found kg·m/s

	print(v > 10.0 * u.m / u.s)     // true
	// let bad := v > 10.0          // ERROR: cannot compare m/s and a plain number

	print(marathon > 26.2 * u.mile) // true
}
```

A wrong return type is caught in the function:

```mete
const u := @import("std").units

fn wrong(m: u.Mass, v: u.Velocity) -> u.Energy {
	0.5 * m * v * v
	// m * v                        // ERROR: returns kg·m/s, expected J (kg·m²/s²)
}

fn main() {
	print(wrong(2.0 * u.kg, 3.0 * u.m / u.s))   // 9.0 J
}
```

## Plain numbers {#units.dimensionless}

A result without dimension, such as a ratio of two lengths, is a plain
`f64`, so it goes straight into `math.sin`, `exp`, `log` and the like.
Angles are dimensionless (radians).

```mete
const u := @import("std").units
const math := @import("std").math

// Projectile range on flat ground.
fn range(v0: u.Velocity, angle: f64, g: u.Acceleration) -> u.Length {
	v0 * v0 * math.sin(2.0 * angle) / g
}

fn main() {
	let marathon := 42.195 * u.km
	let ratio := marathon / (100.0 * u.m)
	print(ratio)                    // 421.95
	print(@typeName(@typeOf(ratio)))    // f64
	print(range(20.0 * u.m / u.s, math.PI / 4.0, 9.81 * u.m / u.s ** 2))   // 40.77471967380224 m

	let car := 1500.0 * u.kg
	let weight := car * (9.81 * u.m / u.s ** 2)
	print(weight)                   // 14715.0 N
	print(weight * (12.0 / 30.0))   // 5886.0 N
}
```

## Reading a value in a unit {#units.in}

`q.in(unit)` gives a plain `f64` in the unit asked for. The unit must
have the same dimension. Format specs (`{v:.3}`) apply to the number and
keep the unit.

```mete
const u := @import("std").units

fn main() {
	let v := (100.0 * u.m) / (9.58 * u.s)
	let e := 0.5 * (94.0 * u.kg) * v * v
	let kmh := v.in(u.km / u.h)
	print(kmh)                      // 37.578288100208766
	print(v.in(u.m / u.s))          // 10.438413361169102
	// v.in(u.kg)                   // ERROR: m/s cannot be shown in kg

	print("speed: {v:.3}")          // speed: 10.438 m/s
	print("speed: {kmh:.1} km/h")   // speed: 37.6 km/h
	print("energy: {e:.0}")         // energy: 5121 J
}
```

## Powers and roots {#units.pow}

`x ** n` works on a quantity when the exponent is an integer literal: the
compiler must know it to compute the new dimension. `x.sqrt()` needs even
exponents (m² gives m).

```mete
const u := @import("std").units

fn main() {
	let area := (3.0 * u.m) ** 2
	print(area)                     // 9.0 m²
	print(area.sqrt())              // 3.0 m
	let n := 2
	// let bad := (3.0 * u.m) ** n  // ERROR: `**` on a quantity needs an integer literal exponent
	// let bad := (3.0 * u.m).sqrt()    // ERROR: the square root of m is not a whole unit
}
```

## Arrays and your own units {#units.custom}

Quantities go in arrays and loops like any value. A unit of your own is
just a constant quantity.

```mete
const u := @import("std").units

fn main() {
	let distances := [5.0 * u.km, 10.0 * u.km, 21.1 * u.km]
	let mut sum := 0.0 * u.m
	for x in distances {
		sum += x
	}
	print(sum.in(u.km))             // 36.1

	const ly := 9.4607e15 * u.m     // light year
	const au := 1.495978707e11 * u.m    // astronomical unit
	let proxima := 4.2465 * ly
	print(proxima.in(au))           // 268552.3688406348

	print(@sizeOf(u.Velocity))      // 8
}
```

`@sizeOf(u.Velocity)` is 8: just an `f64` inside. `d / t` compiles to one
division.

## Temperatures {#units.temperature}

Temperatures with an offset (°C, °F) are not plain multiples of K.
`u.celsius(20.0)` makes a `Temperature` (293.15 K); `t.in_celsius()` reads
it back. Differences of temperatures are ordinary K quantities.

```mete
const u := @import("std").units

fn main() {
	let room := u.celsius(20.0)
	print(room)                     // 293.15 K
	print(room.in_celsius())        // 20.0
}
```

## How std.units is written {#units.how}

`std.units` is ordinary Mete. Generic struct parameters can be values of
any type known at compile time, here `D: Dim`, and a function can return
a type (`Out`). In short:

```mete {.fragment}
// Exponents of the 7 SI base dimensions.
pub struct Dim {
	length: i8 = 0
	mass: i8 = 0
	time: i8 = 0
	current: i8 = 0
	temp: i8 = 0
	amount: i8 = 0
	light: i8 = 0
}

// The value is always stored in SI base units.
pub struct Quantity[T: Float = f64, D: Dim] {
	value: T

	// + and -: only the same D, so `d + t` is a plain type error.
	pub fn add(self, o: Quantity[T, D]) -> Quantity[T, D] {
		Quantity[T, D]{value: self.value + o.value}
	}

	// * and /: the result's D is computed at compile time.
	pub fn mul[D2: Dim](self, o: Quantity[T, D2]) -> Out(T, D.plus(D2)) {
		// the body is not shown
	}

	pub fn rmul(self, k: T) -> Quantity[T, D] {
		Quantity[T, D]{value: k * self.value}
	}

	pub fn in(self, unit: Quantity[T, D]) -> T {
		self.value / unit.value
	}
}

// A dimensionless result becomes a plain number.
fn Out(T: type, D: Dim) -> type {
	if D == Dim{} { T } else { Quantity[T, D] }
}

pub const m := Quantity[f64, Dim{length: 1}]{value: 1.0}
pub const km := 1000.0 * m
```

## Not here {#units.not}

| Looked for | In Mete |
|---|---|
| money, pixels, pieces | a struct with one field: `struct Px { n: i64 }` |
| units chosen while the program runs | a plain number and an `enum` of units |
| a unit's own text (`5 km`) | `"{d.in(units.km)} km"` |

## Open {#units.open}

- undecided: custom base dimensions (currency, pixels, items) beyond the
  7 SI ones.
