# std.par {#std-par}

`std.par` runs the items of an array on all processors. `mete doc std.par`
lists every item; [parallel loops](#concurrency.par) explains it.

```mete
const par := @import("std").par

fn main() {
	let xs := [1, 2, 3, 4]
	print(par.map(xs, fn(x: i64) -> i64 { x * x }))     // [1, 4, 9, 16]
	print(par.sum(xs))                                  // 10
	print(par.reduce(xs, fn(a: i64, b: i64) -> i64 { if a > b { a } else { b } }))      // 4
}
```

`par.each(xs, f)` changes the items in place. The results are in the order
of the items, whatever ran first. An array shorter than `grain` (4096
items) runs on one processor: with items that each take long, pass a
small one, `par.map(files, load, grain: 1)`.

`par.both(a, b)` calls two functions, maybe at the same time, and comes back
when both are done. In a `web` module everything runs in one piece unless
its profile has [workers](#wasm.workers).

`reduce` needs an `f` for which the grouping does not matter (`+`, `max`),
and a sum of floats may differ in the last digits from a plain loop's.
