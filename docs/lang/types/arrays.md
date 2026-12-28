# Arrays and slices {#arrays}

Level: beginner. Read first: [variables](#variables), [control flow](#control).

Three shapes hold items of one type:

| Written | Name | What it is |
|---|---|---|
| `[N]T` | fixed array | `N` items, a value (copied by `=`) |
| `[]T`, `[]mut T` | slice | a view of items that live elsewhere |
| `[..]T` | dynamic array | grows; its items are on the heap |

A fixed or dynamic array becomes a slice where one is expected, without a
copy. Indexes are checked in every mode. `len(x)` counts the items; `x in
xs` is `xs.contains(x)`.

## Fixed arrays {#arrays.fixed}

`[N]T` has its length in the type, known at compile time. It lives on the
stack: no allocation. A literal `[1, 2, 3]` is a fixed array (`[3]i64`);
with a declared type, the literal takes that type. A variable declared
without a value is zero-initialized.

```mete
fn main() {
	let a := [1, 2, 3]
	let b: [3]f32 = [1.0, 2.0, 3.0]
	let mut z: [100]f64
	z[5] = 2.5
	print(a[0])                 // 1
	print(len(a))               // 3
	print(b[2])                 // 3.0
	print(z[0])                 // 0.0
	// a[0] = 10                // ERROR: `a` is immutable
	// a[3]                     // ERROR: index 3 out of bounds for [3]i64
}
```

A fixed array is a value: `=` copies it. Small fixed-size grids can be
nested fixed arrays, `[4][4]f32`; larger multi-dimensional arrays are the
`std.nd` library.

```mete
fn main() {
	let a := [1, 2, 3]
	let mut c := a
	c[0] = 99
	print(a)                    // [1, 2, 3]
	print(c)                    // [99, 2, 3]
}
```

### Repeated items {#arrays.repeat}

`[v; N]` is a fixed array of `N` copies of `v`: `[0; 256]`, `[none; 8]`.
`N` is known while checking types, as in `[N]T`: a literal, a constant,
or a `[N: i64]` parameter. `v` is computed once, and every item is a copy
of its own, as by `.clone()`: a change of one leaves the others alone. A
value with a destructor cannot be repeated. A dynamic array of copies is
`xs.resize(n, v)`.

```mete
fn main() {
	let sevens := [7; 4]
	print(sevens)               // [7, 7, 7, 7]
	let a := [1, 2, 3]
	// let bad_count := [0; len(a)]   // ERROR: the count of `[v; N]` must be known while checking types
}
```

## Indexes {#arrays.index}

Indexes are checked in every mode. An index known at compile time to be
outside is a compile error; one known only at run time panics. A
negative index panics too: there is no `a[-1]`. Turning the checks off
for a hot loop is an explicit opt-in (see the low-level chapter).

```mete
fn main() {
	let a := [1, 2, 3]
	let mut i := 3
	// print(a[i])              // PANIC: index 3 out of bounds
	i = -1
	// print(a[i])              // PANIC: negative index
	print(a[i + 1])             // 1
}
```

## Slices {#arrays.slices}

`[]T` is a view into items that live elsewhere: a pointer and a length,
no copy, no allocation. `[]mut T` is a view whose items may be changed.
Slicing takes a range; open ranges exist only for slicing: `a[2..]`,
`a[..2]`, `a[..]`.

```mete
fn main() {
	let nums := [10, 20, 30, 40, 50]
	print(nums[1..4])           // [20, 30, 40]
	print(nums[2..])            // [30, 40, 50]
	print(nums[..2])            // [10, 20]
	print(nums[..])             // [10, 20, 30, 40, 50]
}
```

Fixed and dynamic arrays turn into slices where a slice is expected. This
is the one implicit conversion: it never copies and never changes a
value. Slices are how functions take "a list of something". A `[]mut T`
parameter needs a mutable array.

```mete
fn sum(xs: []f64) -> f64 {
	let mut total := 0.0
	for x in xs {
		total += x
	}
	total
}

fn scale(xs: []mut f64, k: f64) {
	for i in 0..len(xs) {
		xs[i] *= k
	}
}

fn main() {
	let data := [1.0, 2.0, 3.0, 4.0]
	print(sum(data))            // 10.0
	print(sum(data[1..3]))      // 5.0
	let mut v := [2.0, 4.0, 6.0]
	scale(v, 0.5)
	print(v)                    // [1.0, 2.0, 3.0]
	let mut ys: [..]f64
	ys.append(1.5)
	print(sum(ys))              // 1.5
	// scale(data, 2.0)         // ERROR: `data` is immutable
}
```

### No overlap in a call {#arrays.no-overlap}

In a call of a function or method, an argument the callee may change
the items of, a `[]mut T` view or a `mut` array (the receiver too),
shares no items with another argument of the same call. A function may then take its parameters as apart: what it
writes through one is not what it reads through another, and
[`mete prove`](../contracts.md#contracts.prove) proves each function
that way.

Two arguments written from one variable, one inside the other, are a
compile error, even where their ranges do not meet: `split_mut` gives
two parts that do not overlap.

Two more pairs are the same error: two `mut` arguments, one inside an
item or a map's entry of the other (`f(m[k], m)`), for a change of the
outer one may free the inner one; and a changed argument with a closure
written in the same call that uses its variable
(`par.each(xs, fn(x: mut i64) { x += xs[0] })`). Read what the closure
needs into a `let` first.

```mete
fn add_into(dst: []mut i64, src: []i64) {
	for i in 0..len(dst) {
		dst[i] += src[i]
	}
}

fn main() {
	let mut xs := [..][1, 2, 3, 4]
	let ys := [..][10, 20]
	add_into(xs[0..2], ys)
	print(xs)                           // [11, 22, 3, 4]
	// add_into(xs[0..2], xs[2..])     // ERROR: two arguments of one call reach the items of `xs`
	let a, b := xs.split_mut(2)
	add_into(a, b)
	print(xs)                           // [14, 26, 3, 4]
}
```

Where the compiler cannot tell, two views held in variables or
parameters, `--dev` compares their places before the call and a
`[]mut` one that shares an item with the other panics, naming both;
`--release` does not look.

```mete
fn add_into(dst: []mut i64, src: []i64) {
	for i in 0..len(dst) {
		dst[i] += src[i]
	}
}

fn twice(dst: []mut i64, src: []i64) {
	add_into(dst, src)
	add_into(dst, src)
}

fn main() {
	let mut xs := [..][1, 2, 3]
	let ys := [..][1, 1, 1]
	twice(xs, ys)
	print(xs)                           // [3, 4, 5]
	let view := xs[1..]
	// twice(xs[0..2], view)           // PANIC: `xs[0..2]` and `view` overlap in a call of `twice`
}
```

The builtins keep their own rules: `dst.copy_from(src)` may overlap.

## Dynamic arrays {#arrays.dynamic}

`[..]T` grows as needed. Its items live on the heap: `[..]` in the code
marks where memory is allocated. A literal becomes a dynamic array with
the prefix, `[..][1, 2, 3]`, or with a written type,
`let xs: [..]i64 = [1, 2, 3]`. A fixed array cannot grow.

A dynamic array is owned by one name: `let b := xs` moves it, and `xs`
cannot be used after; `xs.clone()` is the copy. A fixed array is a value
and `=` copies it.

An empty one needs its type written: `let xs: [..]str = []`. There is no
expression for it (`[..]str[]`): give the value a `let` with a type first
where the place does not say it.

```mete
fn main() {
	let xs := [..][1, 2, 3]
	let b := xs
	print(b)                    // [1, 2, 3]
	// print(xs)                // ERROR: `xs` was moved into `b`
}
```

```mete
fn main() {
	let mut xs := [..][1, 2, 3]
	let ys: [..]i64 = [4, 5]
	xs.append(4)
	print(xs)                   // [1, 2, 3, 4]
	print(ys)                   // [4, 5]
	let mut bad := [1, 2, 3]
	// bad.append(4)            // ERROR: fixed array cannot grow, use [..][1, 2, 3]
}
```

Growing may move the items to new memory, so a slice into a dynamic
array would become invalid. The array therefore cannot change while a
slice of it is still used.

```mete
fn main() {
	let xs := [..][1, 2, 3]
	let view := xs[0..2]
	// xs.append(9)             // ERROR: `xs` is viewed by `view`
	print(view)                 // [1, 2]
}
```

## Equality {#arrays.eq}

`==` and `!=` compare every item, for fixed arrays, dynamic arrays and
slices alike, when the items can be compared; also one shape with
another (`[..]u8` with `[]u8`). Arrays of different lengths are not
equal.

```mete
fn main() {
	let a := [1, 2, 3]
	print(a == [1, 2, 3])               // true
	let d := [..][1, 2, 3]
	print(d == a[..])                   // true
	print(d[..2] == a[..])              // false
}
```

## Loops {#arrays.for}

`for x in xs` gives the items; `for i, x in xs` the index and the item.
An item that is a tuple is unpacked in the header.

```mete
fn main() {
	let nums := [10, 20]
	for i, x in nums {
		print("{i}: {x}")
	}
	for (name, n) in [("a", 1), ("b", 2)] {
		print("{name}={n}")
	}
	for i, (name, n) in [("c", 3)] {
		print("{i} {name} {n}")         // 0 c 3
	}
}
```

A `for` loop borrows what it walks: inside `for x in xs` (also
`for k, v in m` and `for ch in s`) the collection is read-only, items
included. To change items, loop over the indexes:
`for i in 0..len(xs) { xs[i] = ... }`. To change a map, walk a copy:
`for k, v in m.clone() { m[k] = ... }`.

```mete
fn main() {
	let mut xs := [..][1, 2]
	for x in xs {
		// xs.append(x)         // ERROR: cannot change `xs` while `for` iterates over it
		print(x)
	}
	for i in 0..len(xs) {
		xs[i] *= 10
	}
	print(xs)                   // [10, 20]
}
```

Methods follow. `len(x)` is a built-in for every collection and `str`;
operations that change a collection are methods.

## Every shape {#slice-methods}

These work on slices, fixed arrays and dynamic arrays alike.

### get {#slice.get}

    xs.get(i) -> ?T

The item at `i`, or `none` when `i` is outside: an index that never
panics.

```mete
fn main() {
	let xs := [10, 20, 30]
	print(xs.get(1))            // 20
	print(xs.get(9))            // none
}
```

### contains {#slice.contains}

    xs.contains(x) -> bool

True when an item `==` `x`. The items must be comparable.

```mete
fn main() {
	let xs := [10, 20, 30]
	print(xs.contains(20))      // true
	print(40 in xs)             // false
}
```

### join {#slice.join}

    parts.join(sep) -> str

The strings joined with `sep` between them. For `[]str` and `[..]str`; a
fixed array is joined through its slice, `xs[..].join(sep)`.

```mete
fn main() {
	let parts := [..]["a", "b", "c"]
	print(parts.join("-"))      // a-b-c
}
```

### split {#slice.split}

    xs.split(at) -> ([]T, []T)

Two views: the first `at` items and the rest. Nothing is copied. `xs` is
a variable (the views borrow it).

```mete
fn main() {
	let xs := [1, 2, 3, 4]
	let a, b := xs.split(1)
	print(a)                    // [1]
	print(b)                    // [2, 3, 4]
}
```

### split_mut {#slice.split_mut}

    xs.split_mut(at) -> ([]mut T, []mut T)

As `split`, the two views writable. They do not overlap, so both may be
changed (also by two tasks at once).

```mete
fn main() {
	let mut xs := [..][1, 2, 3, 4]
	let a, b := xs.split_mut(1)
	a[0] = 10
	b[0] = 20
	print(xs)                   // [10, 20, 3, 4]
}
```

### copy_from {#slice.copy_from}

    dst.copy_from(src)

Writes every item of `src` over the items of `dst` (a `[]mut T`, a
mutable `[..]T` or `[N]T`). The two have the same length: a panic
otherwise. They may overlap.

```mete
fn main() {
	let mut dst := [0, 0]
	dst.copy_from([7, 8])
	print(dst)                  // [7, 8]
}
```

## Fixed and dynamic arrays {#array-methods}

### sort {#array.sort also=dynarray.sort}

    xs.sort()

Orders the items, smallest first. The items are `Ordered`. Stable: equal
items keep their order.

```mete
fn main() {
	let mut xs := [3, 1, 2]
	xs.sort()
	print(xs)                   // [1, 2, 3]
}
```

### sort_by {#array.sort_by also=dynarray.sort_by}

    xs.sort_by(f)

Orders by `f: fn(T, T) -> Order`, for any item type. Stable.

```mete
fn main() {
	let mut xs := [..][3, 1, 2]
	xs.sort_by(fn(a: i64, b: i64) -> Order { b.cmp(a) })
	print(xs)                   // [3, 2, 1]
}
```

`a.cmp(b)` is there for numbers, `char` and `str`, and gives `Less`, `Equal`
or `Greater`. By two keys, the second when the first are equal:

```mete
struct Score {
	name: str
	points: f64
}

fn main() {
	let mut all := [..][
		Score{name: "Vali", points: 2.5},
		Score{name: "Ali", points: 9.0},
		Score{name: "Aziz", points: 9.0},
	]
	all.sort_by(fn(a: Score, b: Score) -> Order {
		// The most points first, then by name.
		let by_points := b.points.cmp(a.points)
		if by_points != Order.Equal { by_points } else { a.name.cmp(b.name) }
	})
	for s in all {
		print(s.name)
	}
	// Ali
	// Aziz
	// Vali
}
```

A NaN is `Equal` to everything for `cmp`, so a list of floats with a NaN in
it does not come out in order: take the NaNs out first.

## Dynamic arrays {#dynarray-methods}

`[..]` marks where memory is allocated: `let mut xs := [..][1, 2, 3]`, or
`let mut xs: [..]i64` for an empty one. A slice into a dynamic array may
not be used after the array grows, so the array cannot change while a
view of it is still used.

### append {#dynarray.append}

    xs.append(x)

Adds `x` at the end.

### append_all {#dynarray.append_all}

    xs.append_all(items)

Adds every item of a `[]T` at the end, with one allocation.

### pop {#dynarray.pop}

    xs.pop() -> T

Removes the last item and gives it. An empty array panics, so ask first:
`while len(xs) > 0 { let x := xs.pop() }`.

### insert {#dynarray.insert}

    xs.insert(i, x)

Puts `x` at index `i`; the items from there move up. `i` is `0 … len(xs)`.

### remove {#dynarray.remove}

    xs.remove(i)

Removes the item at `i`; the items after it move down. It gives nothing
back: read `xs[i]` first when the item is wanted.

### reserve {#dynarray.reserve}

    xs.reserve(n)

Makes room for `n` items up front, so appending them does not allocate
again. Optional.

### truncate {#dynarray.truncate}

    xs.truncate(n)

Keeps at most the first `n` items; the memory stays. A negative `n` is a
panic.

### resize {#dynarray.resize}

    xs.resize(n, v)

Makes exactly `n` items: the first ones kept, new ones copies of `v`, each
with its own memory, as by `.clone()`. A negative `n` is a panic. A value
with a destructor cannot be copied this way; `none` can always be given.

```mete
struct File {
	fd: i64

	fn drop(mut self) { print("close {self.fd}") }
}

fn main() {
	let row: [..]i64 = [0, 0]
	let mut grid: [..][..]i64 = []
	grid.resize(2, row)
	grid[0][0] = 7
	print(grid)                 // [[7, 0], [0, 0]]
	let mut open: [..]?File = []
	open.resize(2, none)
	print(len(open))            // 2
	// open.resize(3, File{fd: 1})  // ERROR: `File` has a destructor
}
```

### clear {#dynarray.clear}

    xs.clear()

No items left; the memory stays for what comes next.

```mete
fn main() {
	let mut xs := [..][3, 1, 2]
	xs.append(4)                // [3, 1, 2, 4]
	print(xs.pop())             // 4
	xs.insert(0, 9)             // [9, 3, 1, 2]
	xs.remove(1)                // [9, 1, 2]
	xs.append_all([5, 6])       // [9, 1, 2, 5, 6]
	xs.reserve(100)
	xs.truncate(4)              // [9, 1, 2, 5]
	xs.resize(6, 7)
	print(xs)                   // [9, 1, 2, 5, 7, 7]
	xs.clear()
	print(len(xs))              // 0
}
```

## Edge cases {#arrays.edges}

```mete
fn main() {
	let xs := [3, 1, 2]
	print(xs[1..1])                     // []
	print(xs[..] == [3, 1, 2])          // true
	print(xs.get(9))                    // none
	print(len([[1, 2], [3, 4]][0]))     // 2
	let mut a := xs                     // a fixed array copies
	a.sort()
	print("{a} {xs}")                   // [1, 2, 3] [3, 1, 2]
	let mut d := [..][1, 2, 3, 4]
	d.insert(4, 5)                      // at the end is allowed
	d.remove(0)                         // moves the rest down
	print(d)                            // [2, 3, 4, 5]
	d.truncate(9)                       // longer than it is: nothing
	d.resize(5, 0)
	print(d)                            // [2, 3, 4, 5, 0]
	let mut i := 0
	while i < len(d) {                  // taking out while walking: by index
		if d[i] % 2 == 0 { d.remove(i) } else { i += 1 }
	}
	print(d)                            // [3, 5]
	d.append_all(d.clone())             // itself: a copy first
	print(d)                            // [3, 5, 3, 5]
}
```

## Not here {#arrays.not}

| Looked for | In Mete |
|---|---|
| `xs[-1]` | `xs[len(xs) - 1]` |
| `xs.map(f)`, `filter`, `find`, `reverse`, `sum` | functions: [`std.collections.array`](#std-collections) (`array.map(xs, f)`), or a loop |
| `[x * 2 for x in xs]` | a loop with `append`, or `array.map` |
| `xs + ys` | `append_all`, `array.concat` |
| `a < b` of two arrays | a loop, or `cmp` of a type of one's own |
| `remove` that gives the item | `array.take(xs, i)`; `pop` for the last |
| a step (`xs[::2]`) | `for i := 0; i < len(xs); i += 2` |
| a length known only when it runs, on the stack | `[..]T` |
| `a[i][j]` in one block of memory | `[N][M]T`, or [`std.nd`](#ndarray) |
