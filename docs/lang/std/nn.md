# std.nn {#std-nn}

`std.nn` holds the pieces of a neural network, on `nd.GpuArray`s
([GPU arrays](../ndarray.md#ndarray.gpu)). Each function queues kernels
and returns at once, as a GpuArray's operators do. Shapes are checked
before a kernel is queued; an id or target out of range panics in the
kernel, reported at the next `to_cpu()`. Items are `f32`; ids and
targets are `i32` or `u32`.

| Function | What it gives |
|---|---|
| `nn.softmax(x, axis)` | `exp(x) / sum(exp(x))` along `axis`: each lane sums to 1 |
| `nn.layer_norm(x, gamma, beta, eps = 1e-5)` | each lane of the last axis to mean 0, variance 1, then `* gamma + beta` |
| `nn.gelu(x)` | GELU of every item (GPT-2's tanh form) |
| `nn.take(table, ids)` | the rows of `table` named by `ids`: an embedding |
| `nn.cross_entropy(logits, targets)` | the mean loss of `rows x classes` logits against each row's class, a `GpuArray[f32, 0]` |

## Example {#std-nn.example}

```mete
const nd := @import("std").nd
const nn := @import("std").nn
const gpu := @import("std").gpu

fn main() -> ! {
	let dev := try gpu.request_device()
	let x := nd.array([[1.0 as f32, 2.0, 3.0]]).to(dev)
	let p := nn.softmax(x, 1).to_cpu()
	print(p[0, 2] > p[0, 0])                    // true
	let table := nd.array([[0.0 as f32, 0.5], [1.0, 1.5]]).to(dev)
	print(nn.take(table, nd.array([1 as u32, 0]).to(dev)))  // [[1.0, 1.5], [0.0, 0.5]]
	let logits := nd.array([[0.0 as f32, 0.0]]).to(dev)
	let loss := nn.cross_entropy(logits, nd.array([1 as i32]).to(dev))
	print(loss.to_cpu()[0] > 0.69)              // true
}
```

## Kernels of one's own {#std-nn.own}

`std.nn` is ordinary Mete: generic `@gpu fn`s run on a GpuArray's
buffer. A program writes its own pieces the same way, with
`g.buffer()` (the items row-major), `nd.buffer_for[T](dev, n)` (a buffer
for a result) and `nd.from_buffer[T](dev, buf, shape)` (the result as a
GpuArray).

## Gradients {#std-nn.grad}

Every function here has a `@derivative` rule ([gradients](../grad.md)): a
fused backward kernel, so `@grad` of a model built from them runs its
reverse pass on the GPU too, and a loss of no axes (`cross_entropy`) is
differentiated without waiting for the CPU.

```mete
const nd := @import("std").nd
const nn := @import("std").nn
const gpu := @import("std").gpu

fn loss(w: nd.GpuArray[f32, 2], x: nd.GpuArray[f32, 2], t: nd.GpuArray[u32, 1]) -> nd.GpuArray[f32, 0] {
	nn.cross_entropy(x @ w, t)
}

fn main() -> ! {
	let dev := try gpu.request_device()
	let x := nd.array([[1.0 as f32, 0.0], [0.0, 1.0]]).to(dev)
	let w := nd.zeros_on[f32](dev, [2, 2])
	let t := nd.array([0 as u32, 1]).to(dev)
	let l, g := @grad(loss)(w, x, t)
	print(l.to_cpu()[0] > 0.69)                 // true
	print(g.to_cpu()[0, 0])                     // -0.25
}
