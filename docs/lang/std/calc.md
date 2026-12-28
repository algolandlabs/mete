# std.calc {#std-calc}

`std.calc` is numerical analysis: integrals, derivatives, roots,
differential equations, minima, curves through points. `mete doc std.calc`
lists every item.

```mete
const calc := @import("std").calc

fn main() -> ! {
	let mut square := calc.of(fn(x: f64) -> f64 { x * x })
	print("{calc.integrate(square, 0.0, 3.0).value:.6}")     // 9.000000
	print("{calc.derivative(square, 3.0).value:.6}")         // 6.000000
	let mut f := calc.of(fn(x: f64) -> f64 { x * x - 2.0 })
	print("{try calc.root(f, 0.0, 2.0):.6}")                 // 1.414214
}
```

A function goes in wrapped: `calc.of` for one of one variable,
`calc.field` for the right side of an equation, `calc.surface` for one of
several variables; or a struct of yours with the method `at`, `rate` or
`cost`, when it has data of its own.

| You want | Call |
|---|---|
| ∫ from a to b | `integrate(f, a, b)` → `value`, `err`, `converged` |
| f′(x) | `derivative(f, x)` → `value`, `err` |
| x with f(x) = 0 | `root(f, a, b)`: f has opposite signs at the ends |
| the roots of a polynomial | `poly_roots([1.0, -3.0, 2.0])`, highest power first |
| y′ = f(t, y) | `ode(f, t0, t1, y0)`, then `solution.at(t)` |
| the smallest value | `minimize1(f, a, b)`, `minimize(f, x0)`; `nelder_mead` for one that is not smooth |
| a value between points | `interp(xs, ys, x)`, `spline(xs, ys)` |

```mete
const calc := @import("std").calc

fn main() -> ! {
	let mut decay := calc.field(fn(_t: f64, y: []f64) -> [..]f64 { [-y[0]] })
	let solution := try calc.ode(decay, 0.0, 1.0, [1.0])
	print("{(try solution.at(1.0))[0]:.6}")     // 0.367879

	let mut bowl := calc.surface(fn(x: []f64) -> f64 { (x[0] - 1.0) ** 2 + (x[1] + 2.0) ** 2 })
	let low := calc.minimize(bowl, [0.0, 0.0])
	print("{low.x[0]:.3} {low.x[1]:.3} {low.converged}")     // 1.000 -2.000 true
}
```

## Errors {#std-calc.errors}

| `calc.CalcError` | When |
|---|---|
| `NoSignChange(msg)` | `root` between ends where f has one sign: look for another interval |
| `Domain(msg)` | arrays of different lengths, an x outside the data (or pass `extrapolate: true`) |
| `NoConvergence(msg)` | too many steps |

`integrate` and the minima do not fail: look at `converged`. A minimum is
one near the start, not always the smallest of all.
