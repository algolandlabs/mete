# std.mem {#std-mem}

`std.mem` is what a program sometimes needs to say about memory: take a
value out of its place, drop it now, allocate from an arena. `mete doc
std.mem` lists every item; [memory](#memory) explains ownership.

```mete
const mem := @import("std").mem

struct Queue {
	waiting: [..]str
}

fn main() {
	let mut q := Queue{waiting: ["a", "b"]}
	let batch := mem.take(q.waiting)            // out of the field, an empty array stays
	print(batch)                                // ["a", "b"]
	print(len(q.waiting))                       // 0
}
```

| You want | Take |
|---|---|
| to move a value out of a field or an item | `mem.take(x)`: the zero value of the type (`none`, `[]`, `0`) stays |
| one value on the heap, a recursive type | `mem.Box.new(v)`: [boxes](#generics.box) |
| to end a value before its scope does (a lock, a file) | `mem.drop(x)` |
| many small values freed at once | `mem.Arena` ([allocators](#memory.allocators)) |
| to see how much is allocated | `mem.Tracker`, or `mete build --report-alloc` |
| memory with no heap | `mem.FixedBuffer` |
| a slice of memory C gave | `mem.view(p, n)`, `mem.view_mut(p, n)` |
| a value on a boundary of N bytes | `mem.Aligned[T, N]` |

`mem.view` and `mem.uninit_array` trust you: a wrong length, or an item
that was never written, is not noticed. The items of `uninit_array` are zero
bytes until they are written.

There is no `free`, `delete`, `gc.collect()` and no `sizeof` here: values
free themselves, and the size of a type is `@sizeOf(T)`.
