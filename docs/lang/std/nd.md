# std.nd {#std-nd}

`std.nd` is arrays of one or more dimensions with arithmetic on whole
arrays: what NumPy is in Python. `mete doc std.nd` lists every item;
[n-dimensional arrays](#ndarray) explains them.

```mete
const nd := @import("std").nd

fn main() {
	let a := nd.array([[1.0, 2.0], [3.0, 4.0]])
	print(a.shape())                            // [2, 2]
	print(a.sum())                              // 10.0
	print((a * 2.0)[1, 0])                      // 6.0
	print((a @ nd.eye(2))[0, 1])                // 2.0
	print(nd.arange(0.0, 1.0, 0.25).mean())     // 0.375
}
```

| NumPy | Here |
|---|---|
| `np.array([[1, 2], [3, 4]])` | `nd.array([[1.0, 2.0], [3.0, 4.0]])` |
| `np.zeros((2, 3))`, `np.ones`, `np.full`, `np.eye(3)` | `nd.zeros([2, 3])`, `nd.ones`, `nd.full`, `nd.eye(3)` |
| `np.arange`, `np.linspace` | `nd.arange(start, stop, step)`, `nd.linspace(start, stop, n)` |
| `a[1, 0]`, `a[:, 0]` | [indexing](#ndarray.index) |
| `a + b`, `a * b`, broadcasting | the same: [element-wise](#ndarray.elementwise) |
| `a @ b`, `np.linalg.solve` | `a @ b`, [linear algebra](#ndarray.linalg) |
| `a.reshape`, `a.T` | [views](#ndarray.views) |
| CuPy | [arrays on the GPU](#ndarray.gpu) |

The number of dimensions is part of the type (`nd.Array[f64, 2]`), so a
matrix where a vector is wanted does not compile. Sizes that do not fit
together panic when the program runs, with both shapes in the message.
