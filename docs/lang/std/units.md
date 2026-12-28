# std.units {#std-units}

`std.units` is numbers with units that the compiler checks: metres by
seconds is a speed, and metres and seconds do not add. `mete doc
std.units` lists the units; [units of measure](#units) explains them.

```mete
const units := @import("std").units
const m := units.m
const s := units.s

fn main() {
	let speed := 100.0 * m / (9.58 * s)
	print("{speed:.2}")                         // 10.44 m/s
	print("{speed.in(units.km / units.h):.1}")              // 37.6
	// 1.0 * m + 1.0 * s                        // ERROR: length and time
}
```
