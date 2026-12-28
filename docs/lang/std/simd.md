# std.simd {#std-simd}

`std.simd` is `Vec[T, N]`: `N` numbers worked on by one instruction.
`mete doc std.simd` lists every item; [SIMD](#lowlevel.simd) explains it.

```mete
const simd := @import("std").simd

fn main() {
	let a := simd.Vec[f32, 4].load([1.0, 2.0, 3.0, 4.0])
	let b := a * simd.Vec[f32, 4].splat(2.0)
	print(b.at(3))                              // 8.0
	print(b.sum())                              // 20.0
}
```

`simd.lanes[f32]()` is how many the machine takes at once; a loop goes in
steps of it, and what is left at the end one by one. A plain loop over a
slice is often made into the same by the compiler with `--release`:
measure with `mete bench` before writing this by hand.
