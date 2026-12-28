# Gradients {#grad}

Level: advanced. Read first: [n-dimensional arrays](#ndarray), [functions](#functions).

`@grad(f)` is the derivative of `f`, made by the compiler (reverse mode,
on MIR). It is a function that returns `f`'s value
and its gradient with respect to `f`'s first parameter, in one pass:
JAX's `value_and_grad`. Training a model needs nothing else: no tape, no
graph object, no library of differentiable types.

## The derivative of a function {#grad.basic}

`f` takes its parameters and returns one number: an `f32` / `f64`, or an
array of no axes (`nd.Array[T, 0]`, `nd.GpuArray[T, 0]`: a whole-array
`sum`, `mean`, `nn.cross_entropy`). `@grad(f)` takes the same
parameters and returns `(value, gradient)`; the gradient has the type of
the first parameter.

```mete
fn f(x: f64) -> f64 {
	x * x + 3.0 * x
}

fn main() {
	let y, dy := @grad(f)(2.0)
	print(y)                        // 10.0
	print(dy)                       // 7.0
}
```

## Parameters in a struct {#grad.struct}

The first parameter may be a struct of numbers and arrays (a model's
parameters). Its gradient is the same struct: each field holds the
derivative with respect to that field. The other parameters (a batch of
data) are inputs, not differentiated.

```mete
const nd := @import("std").nd

struct Line {
	w: f64
	b: f64
}

fn loss(p: Line, xs: nd.Array[f64, 1], ys: nd.Array[f64, 1]) -> f64 {
	let err := xs * p.w + p.b - ys
	(err * err).mean()
}

fn main() {
	let xs := nd.array([0.0, 1.0, 2.0])
	let ys := nd.array([1.0, 2.0, 3.0])
	let value, g := @grad(loss)(Line{w: 1.0, b: 0.0}, xs, ys)
	print(value)                    // 1.0
	print(g.w)                      // -2.0
	print(g.b)                      // -2.0
}
```

## What has a derivative {#grad.rules}

- numbers: `+ - * /`, `**`, unary `-`, `std.math`'s `exp`, `log`,
  `sqrt`, `sin`, `cos`, `tanh`, `abs`, `max`, `min`;
- `nd.Array` and `nd.GpuArray`: the same operators with broadcasting,
  `@`, `sum`, `mean`, `max`, `t`, `reshape`, slices, `exp`, `log`,
  `tanh`, `sqrt`, `relu`;
- `std.nn`: `softmax`, `layer_norm`, `gelu`, `take`, `cross_entropy`;
- control flow: `if`, `match`, `for`, `while`, calls of functions with a
  derivative themselves (followed through, as a kernel's subset is).

A value on the way from the first parameter to the result that has no
derivative (`x as i32`, `argmax`, a C function, a comparison used as a
number) is a compile error at its line. `@stop_grad(x)` is `x` with the
way cut: what flows through it counts as a constant.

So is a value on the way that is put into an array, a slice or a map
(`t[0] = x * 2.0`, `t.append(x)`), captured by a closure, or written to
a `mut` argument of a call. Keep it in a variable, a struct or an
`nd.Array`.

An array is one thing to the gradient: what a function takes out of it by
hand (a field, a view of its items) has no derivative. Use its operators
and methods, or give the function a rule with `@derivative`.

```mete
fn bad(x: f64) -> f64 {
	(x as i64) as f64 * x
}

fn fine(x: f64) -> f64 {
	@stop_grad(x as i64) as f64 * x
}

fn main() {
	// let _ := @grad(bad)(2.5)     // ERROR: `x as i64` has no derivative: the gradient of `bad` goes through it (cut it with `@stop_grad`)
	let _, d := @grad(fine)(2.5)
	print(d)                        // 2.0
}
```

## Notes {#grad.notes}

- The gradient is computed where the values are: a GpuArray's on the
  GPU, by kernels.
- Only the first parameter is differentiated. More are put in a struct.
- `@grad(f)` takes its arguments as `f` does: a `mut` parameter (a log, a
  counter) is changed once.
- In the parameter struct, fields that are not numbers or arrays (a
  size, a name) are carried over unchanged into the gradient struct: `g.layers == p.layers`.
  They are what the parameter began with, also when `f` owns or changes it.
  They are copied, so a field with a destructor (an open file) is an error;
  so is a call on the way of the gradient that takes such a value.
- A library may give a function its own derivative:
  `@derivative(softmax) fn softmax_back(x, axis, y, dy) -> dx` takes the
  arguments, the result and the result's gradient, and returns the
  gradient of each differentiable parameter: the one, or a tuple of
  them in order (`(dx, dw)`); `@grad` uses it instead of following the
  function's body (a fused backward kernel, JAX's `custom_vjp`). A rule
  of a generic function is generic with the same parameters, the rule of a
  function of a generic type with the type's parameters, then the
  function's. A function has one rule. A rule may
  leave out the gradients of plain number parameters (`layer_norm`'s `eps`, the `k` of `a * k` on the GPU,
  where reading a number back waits): it then gives only the others',
  and a gradient asked for through such a number is a compile error.
