# N-dimensional arrays {#ndarray}

Level: advanced. Read first: [arrays](#arrays), [operators](#operators).

`std.nd` gives n-dimensional arrays for scientific code. Tensors are a
library, not syntax. The language adds only small pieces of sugar that any
type can use ([below](#ndarray.sugar)):

| Written | Means |
|---|---|
| `a[i, j]` | `a.index((i, j))` |
| `a[1, ..]` | `a.slice((1, ..))`: some indexes are ranges |
| `a[i, j] = v` | `a.set_index((i, j), v)` |
| `a @ b` | `a.matmul(b)` |

The types (`N` is the number of dimensions, known at compile time):

| Type | What it is |
|---|---|
| `nd.Array[T, N]` | owns its data (on the heap; moves like `[..]T`) |
| `nd.View[T, N]` | a view: shape and strides into an Array, no copy |
| `nd.Matrix` | `nd.Array[f64, 2]` |
| `nd.Vector` | `nd.Array[f64, 1]` |

An Array turns into a View when passed, as `[..]T` turns into `[]T`, so
functions take views and accept whole arrays and slices of arrays alike.

## Creating arrays {#ndarray.create}

| Call | Gives |
|---|---|
| `nd.array([[1.0, 2.0], …])` | an Array from nested array literals |
| `nd.zeros([3, 4])`, `nd.ones([5])` | filled with 0 or 1; `f64` unless given: `nd.zeros[i32]([3, 4])` |
| `nd.arange(start, end, step)` | `start`, `start + step`, … below `end` |
| `nd.linspace(start, end, n)` | `n` evenly spaced values, both ends included |
| `nd.eye(n)` | the identity matrix |
| `nd.rand.normal(shape, seed: s)` | normally distributed random values |
| `nd.from(raw)` | an Array from a `[..]T`, without copying: the data moves in |

`a.shape()` gives the shape, `a.size()` the number of elements, and
`len(a)` the size of the first dimension.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])    // Array[f64, 2], shape [2, 3]
	print(a.shape())                // [2, 3]
	print(a.size())                 // 6
	print(len(a))                   // 2
	print(nd.zeros[i32]([2, 2]))    // [[0, 0], [0, 0]]
	print(nd.ones([3]))             // [1.0, 1.0, 1.0]
	print(nd.arange(0.0, 1.0, 0.25))    // [0.0, 0.25, 0.5, 0.75]
	print(nd.linspace(0.0, 1.0, 5)) // [0.0, 0.25, 0.5, 0.75, 1.0]
	print(nd.eye(2))                // [[1.0, 0.0], [0.0, 1.0]]
	let raw := [..][1.0, 2.0, 3.0, 4.0]
	print(nd.from(raw))             // [1.0, 2.0, 3.0, 4.0]
	let g := nd.rand.normal([1000, 3], seed: 42)
	print(g.shape())                // [1000, 3]
}
```

### Default element type {#ndarray.default-type}

The element type defaults to `f64` because a generic parameter can have a
default, written like a parameter default:

```mete {.fragment}
fn zeros[T = f64, N: i64](shape: [N]i64) -> Array[T, N] {
	// the body is not shown
}
```

## Indexing and slicing {#ndarray.index}

`a[i, j]` gives one element. An index that is a range (`..`, `a..b`)
gives a view, with one dimension per range. `step(k)` keeps every k-th
element. Assigning to an index or slice writes the elements; a scalar is
broadcast over a whole row or column. Writing needs a `let mut` array.
An index out of bounds panics, naming the axis and its size.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	print(a[1, 2])                  // 6.0
	print(a[1, ..])                 // [4.0, 5.0, 6.0]
	print(a[.., 0])                 // [1.0, 4.0]
	print(a[0..2, 1..3])            // [[2.0, 3.0], [5.0, 6.0]]
	print(nd.arange(0.0, 10.0, 1.0).step(2))    // [0.0, 2.0, 4.0, 6.0, 8.0]

	let mut m := nd.zeros([3, 3])
	m[0, 0] = 1.0
	m[1, ..] = 7.0                  // a whole row: scalar broadcast
	m[.., 2] = nd.array([1.0, 2.0, 3.0])    // a whole column
	print(m)                        // [[1.0, 0.0, 1.0], [7.0, 7.0, 2.0], [0.0, 0.0, 3.0]]
	// a[0, 0] = 9.0                // ERROR: `a` is immutable
	// print(a[5, 0])               // PANIC: index 5 out of bounds for axis 0 (size 2)
}
```

## Element-wise math {#ndarray.elementwise}

`+ - * / **` work element by element, between two arrays or an array and
a number. `-a` negates every element. `nd.sin` and the other math
functions apply to every element; `a.map(f)` applies any function.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	print(a * 2.0)                  // [[2.0, 4.0, 6.0], [8.0, 10.0, 12.0]]
	print(2.0 * a)                  // [[2.0, 4.0, 6.0], [8.0, 10.0, 12.0]]
	print(a + a)                    // [[2.0, 4.0, 6.0], [8.0, 10.0, 12.0]]
	print(a ** 2.0)                 // [[1.0, 4.0, 9.0], [16.0, 25.0, 36.0]]
	print(nd.sin(a)[0, 0])          // 0.8414709848078965
	print(a.map(fn(t: f64) -> f64 { t * t + 1.0 }))     // [[2.0, 5.0, 10.0], [17.0, 26.0, 37.0]]
}
```

### Number on the left: r-methods {#ndarray.rmethods}

In `2.0 * a` the left side is a plain number, so the compiler also looks
for `rmul` on the right side: `a.rmul(2.0)`. The same holds for `radd`,
`rsub`, `rdiv` and `rpow`. The r-method is used only when the left side
is a built-in number.

### Broadcasting {#ndarray.broadcast}

Shapes are lined up from the right; dimensions of size 1 or missing ones
stretch. `[2, 3] + [3]` adds the row to each row. Shapes that do not line
up panic with both shapes in the message.

```mete
const nd := @import("std").nd

fn standardize(a: nd.View[f64, 2]) -> nd.Matrix {
	let mu := a.mean(axis: 0)       // one mean per column, shape [cols]
	let sd := a.std(axis: 0)
	(a - mu) / sd                   // [rows, cols] - [cols]
}

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	print(a + nd.array([10.0, 20.0, 30.0]))     // [[11.0, 22.0, 33.0], [14.0, 25.0, 36.0]]
	let zs := standardize(a)
	print(zs)                       // [[-1.0, -1.0, -1.0], [1.0, 1.0, 1.0]]
	// print(a + nd.array([1.0, 2.0]))  // PANIC: shapes [2, 3] and [2] do not broadcast
}
```

### Comparisons {#ndarray.compare}

Comparison operators stay boolean. Element-wise tests are methods:
`a.filter(f)`, `a.gt(0.5)` (an `Array[bool, N]`), `nd.where(...)`.

## Reductions {#ndarray.reduce}

`sum`, `mean`, `std` and `max` reduce the whole array, or one axis with
`axis:`. `argmax` gives the index of the largest element. `filter` keeps
the elements a function accepts, as a 1-dimensional array. `clip(lo, hi)`
limits every element to the range.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	print(a.sum())                  // 21.0
	print(a.sum(axis: 0))           // [5.0, 7.0, 9.0]
	print(a.sum(axis: 1))           // [6.0, 15.0]
	print(a.mean())                 // 3.5
	print(a.max())                  // 6.0
	print(a.argmax())               // [1, 2]
	print(a.filter(fn(t: f64) -> bool { t > 2.5 }))     // [3.0, 4.0, 5.0, 6.0]
	print(a.clip(2.0, 5.0))         // [[2.0, 2.0, 3.0], [4.0, 5.0, 5.0]]
}
```

## Linear algebra {#ndarray.linalg}

`a @ b` is matrix multiplication (`a.matmul(b)`); a matrix times a vector
gives a vector. `a.t()` is the transpose, a view. `nd.linalg.inv` and
`nd.linalg.solve` return an error union (a singular matrix is an error);
`nd.linalg.det` gives the determinant. Inner sizes that do not match
panic with both shapes.

```mete
const nd := @import("std").nd

fn main() -> ! {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	let w := nd.array([[1.0, 0.0],
	                   [0.0, 2.0],
	                   [1.0, 1.0]])     // shape [3, 2]
	let p := a @ w
	print(p)                        // [[4.0, 7.0], [10.0, 16.0]]
	print(a.t())                    // [[1.0, 4.0], [2.0, 5.0], [3.0, 6.0]]
	let inv := try nd.linalg.inv(p)
	print(inv.shape())              // [2, 2]
	let sol := try nd.linalg.solve(p, nd.array([1.0, 2.0]))
	print(sol.shape())              // [2]
	let dt := nd.linalg.det(p)
	print("{dt:.1}")                // -6.0
	let g := nd.rand.normal([1000, 3], seed: 42)
	print((g @ nd.array([1.0, 0.0, -1.0])).shape())     // [1000]
	// print(a @ a)                 // PANIC: [2, 3] @ [2, 3]: inner sizes 3 and 2
}
```

### The @ operator {#ndarray.matmul}

`@` is matrix multiply when it follows an operand (`a @ b`), and a
compiler builtin when it starts an operand (`@import(...)`), just as
`-a` / `a - b` and `&x` / `a & b`. It has the precedence of `*`; `@=`
exists too.

## Reshape, copy, views {#ndarray.views}

`a.reshape(shape)` gives a view with another shape, no copy. `a.clone()`
copies explicitly; cloning a view gives an Array of its own. Views follow
the ownership rules of views: they live in locals, parameters and return
values, and keep the array from changing while used.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0, 3.0],
	                   [4.0, 5.0, 6.0]])
	let flat := a.reshape([6])
	print(flat)                     // [1.0, 2.0, 3.0, 4.0, 5.0, 6.0]
	print(flat.reshape([3, 2]))     // [[1.0, 2.0], [3.0, 4.0], [5.0, 6.0]]
	let mine := a[0..2, 1..3].clone()
	print(mine)                      // [[2.0, 3.0], [5.0, 6.0]]
}
```

## Example: heat diffusion {#ndarray.example}

```mete
const nd := @import("std").nd

fn main() {
	let mut grid := nd.zeros([10, 10])
	grid[0, ..] = 100.0             // hot top edge
	for step in 0..50 {
		let up    := grid[0..8,  1..9]
		let down  := grid[2..10, 1..9]
		let left  := grid[1..9,  0..8]
		let right := grid[1..9,  2..10]
		let next := (up + down + left + right) * 0.25
		grid[1..9, 1..9] = next
	}
	print(grid[1, 5] > grid[5, 5])  // true
}
```

## Index sugar for any type {#ndarray.sugar}

The index forms are not special to `std.nd`:

| Written | Calls |
|---|---|
| `a[i, j]` | `a.index((i, j))` |
| `a[1, ..]` | `a.slice((1, ..))` |
| `a[i, j] = v` | `a.set_index((i, j), v)` |
| `a[i, j] += v` | `a.set_index((i, j), a[i, j] + v)` |

In `a[f(), 1] += v` the indexes are worked out once, so `f` runs once. The
guard of a [lock](#concurrency.shared) is indexed as the value
it guards.

`..`, `a..` and `..b` are range values, so `a[.., 0]` needs nothing more.
`slice` may give another type than `index` (a view, not an item): its rank
is `@rangesIn(I)`, the number of ranges among the indexes.

All of `std.nd` is ordinary Mete: generics with a dimension parameter
(`Array[T, N]`), operators as methods, views and ownership, `std.par` for
large arrays. A user can write their own tensor library the same way.

## Shapes and speed {#ndarray.shapes}

Shapes are runtime values; only the number of dimensions is in the type.
So shape errors are panics with both shapes in the message. Small
fixed-size matrices can use nested fixed arrays: `[4][4]f32`.

Element-wise loops are vectorized (SIMD); large arrays are split over
cores with `std.par`; `matmul`, `inv` and `solve` call BLAS / LAPACK
through C interop. `mete build --lib --python` exposes `nd.Array` to NumPy
without copying (the buffer protocol).

The debug probe `a ?` on an array shows its type, shape, values (rows
elided when large) and `min`, `max`, `mean`, `std` and the count of NaNs.

## Arrays on the GPU {#ndarray.gpu}

`nd.GpuArray[T, N]` holds its items in a GPU buffer. `a.to(dev)` copies
an Array to the device, `g.to_cpu()` copies it back. Copies are never
hidden: an operation takes two arrays on the same side, and mixing a
`GpuArray` with an `Array` is a compile error.

```mete
const nd := @import("std").nd
const gpu := @import("std").gpu

fn main() -> ! {
	let dev := try gpu.request_device()
	let a := nd.array([[1.0 as f32, 2.0], [3.0, 4.0]]).to(dev)
	let b := nd.ones_on[f32](dev, [2, 2])
	let c := (a + b) * 2.0 @ a.t()          // three kernels, queued
	print(c.shape())                        // [2, 2]
	let back := c.to_cpu()                  // waits for them
	print(back[0, 0])                       // 16.0
	print(a.sum().to_cpu()[0])              // 10.0
	// let x := nd.zeros([2]).to(dev)       // ERROR: `f64` does not exist on the GPU: use `f32`
	// let y := a + nd.ones[f32]([2, 2])    // ERROR: this array is on the GPU and the other on the CPU: copy one with `to(dev)` or `to_cpu()`
}
```

- Item types are `f32`, `i32` and `u32`: the numbers a GPU kernel has
  ([gpu](gpu.md)).
- Each operator queues a kernel and returns at once; only `to_cpu()`
  waits. A panic in a kernel (a shape mistake found on the GPU, an index
  past the end) is reported at that `to_cpu()`, naming the operation.
- Shape mistakes known before a kernel runs panic at the operator, as on
  the CPU: `a @ b` with shapes `[2, 3]` and `[2, 3]` panics there.
- A result is a new GpuArray; `t()`, `reshape` and slicing give views of
  the same buffer without a kernel.
- Where the GPU's time goes: `dev.profile(true)` runs every kernel by
  itself and waits for it (slower as a whole); `dev.kernel_times()`
  then gives each kernel's name, total milliseconds and runs, and
  `dev.kernel_run_counts()` the runs alone (always counted).
- `@` picks its kernel by shape: 4 x 8 results a call when there are
  many results, the inner range in summed chunks when it is long and
  the results few, one result a call for a short inner size, tiles
  otherwise. The values agree to rounding (sums are taken in another
  order).
- Creating: `nd.zeros_on[T](dev, shape)`, `ones_on`, `full_on`,
  `arange_on`; the device is part of every GpuArray (`g.device()`).

The operations: `+ - * /` with arrays and numbers (broadcasting as on the
CPU), the methods `exp`, `log`, `tanh`, `sqrt` (of `f32` items), `abs`
and `relu` (`g.exp()`), `sum`, `max`, `mean`
over all or one axis, `@`, `t`, `reshape`. A reduction over all items is a
`GpuArray[T, 0]`: it stays on the GPU, so the queue does not stop; read it
with `.to_cpu()[0]`.

The model pieces, `softmax(axis)`, `layer_norm`, `gelu`, `take` (rows by
index, an embedding) and `cross_entropy`, are in `std.nn` and take
GpuArrays (`nn.softmax(g, 1)`); `std.nd` stays a general array library.

## Not here {#ndarray.not}

| Looked for in NumPy | In Mete |
|---|---|
| `a[1:3, 0]` | `a[1..3, 0]` |
| `a[-1]` | `a[n - 1]` |
| `a[a > 0]` (a mask as an index) | `nd.where`, or a loop |
| `dtype` that changes while it runs | the type is part of the array's type: `Array[f32, 2]` |
| `a.T` | `a.t()` |
| `np.random` | [`std.rand`](#std-rand) fills a list, `nd.from` takes it |
