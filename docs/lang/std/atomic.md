# std.atomic {#std-atomic}

`std.atomic` is single values that several threads, or an interrupt and
the main program, change without a lock: `Atomic[T]`, `Ring[T, N]`,
`fence`. `mete doc std.atomic` lists every item; [atomics](#lowlevel.atomic)
explains the orders.

```mete
const atomic := @import("std").atomic

fn main() {
	let mut n := atomic.Atomic[i64].new(1)
	print(n.add(5))                             // 1
	print(n.load())                             // 6
	print(n.compare_exchange(6, 10))            // true
}
```

`add` gives the value from before. The order is `SeqCst` when none is
named, which is always right; the others are faster and easy to get wrong.

Ordinary programs share a counter between tasks with
`task.Shared.new(task.Atomic[i64].new(0))`, a handle that closures can
capture ([shared state](#concurrency.shared)); this package is for globals
and for programs without an operating system.
