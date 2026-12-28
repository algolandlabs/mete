# std.collections {#std-collections}

`std.collections` is the containers beside the two the language has
itself, the array ([arrays](#arrays)) and the map ([map](#map)): a heap, a
queue with two ends, a set, a map and a set that keep their keys in order,
a cache of bounded size, a set of bits; and the functions over arrays that
are not methods of an array. `mete doc std.collections` lists every item.

```mete
const col := @import("std").collections

fn main() {
	let words := ["pear", "fig", "pear", "apple", "fig", "pear"]
	let mut counts := col.OrderedMap[str, i64].new()
	for w in words {
		let n := counts.get(w) else 0
		counts.insert(w, n + 1)
	}
	print(counts)                               // {"apple": 1, "fig": 2, "pear": 3}
	print(counts.first())                       // ("apple", 1)
}
```

## Which one {#std-collections.which}

| The need | Take | Costs |
|---|---|---|
| items in a row, added at the end | the array `[..]T` | index, `append`, `pop`: constant |
| a value by its key, any order | the map `map[K]V` | `get`, `insert`, `remove`: constant |
| added at both ends, taken from both | `Deque[T]` | both ends and an index: constant |
| the smallest (or largest) first | `Heap[T]` | `push`, `pop`: logarithmic; `peek`: constant |
| "have I seen it?" | `Set[K]` | `insert`, `contains`, `remove`: constant |
| the same, for small whole numbers | `BitSet` | a bit an item; set operations a word at a time |
| keys in order, the nearest key, a range of keys | `OrderedMap[K, V]`, `OrderedSet[K]` | everything logarithmic |
| the last N things used | `LruCache[K, V]` | `get`, `put`: constant |

A key of `Set`, `LruCache` and the map is `Hashable` and `Equal`; an item
of `Heap` and a key of `OrderedMap` and `OrderedSet` is `Ordered`
([prelude interfaces](#interfaces.prelude)). Numbers, strings and tuples of
them are all three; a struct of yours is `Ordered` by having `cmp`.

The types are generic and are written with their item's type:
`col.Heap[i64].new()`, `col.OrderedMap[str, i64].new()`. `BitSet` is
not generic.

## Heap {#std-collections.heap}

The smallest item comes out first; `new_max` and `from_max` make a heap
whose largest does.

```mete
const col := @import("std").collections

fn main() {
	let mut h := col.Heap[i64].new()
	h.push(5)
	h.push(1)
	h.push(3)
	print(h.peek())                             // 1
	print(h.pop())                              // 1
	print(h.len())                              // 2

	let mut top := col.Heap[i64].from_max([3, 9, 4])
	print(top.pop())                            // 9
	print(top.into_sorted())                    // [4, 3]
}
```

The order is the item's own `cmp`, so a struct chooses what comes first:

```mete
const col := @import("std").collections

struct Job {
	priority: i64
	name: str

	pub fn cmp(self, other: Job) -> Order {
		self.priority.cmp(other.priority)
	}
}

fn main() {
	let mut jobs := col.Heap[Job].new()
	jobs.push(Job{priority: 2, name: "mail"})
	jobs.push(Job{priority: 1, name: "backup"})
	for job in jobs {
		print(job.name)
	}
}
```

This prints `backup`, then `mail`.

Items that compare equal come out in no particular order: for first come,
first served among equals, put a counter into the struct and compare it
second.

The N largest of many items need a heap of N, not a sort of all:
`push_pop` adds an item and takes the smallest out in one step.

```mete
const col := @import("std").collections

fn main() {
	let scores := [40, 95, 12, 77, 88, 61]
	let mut best := col.Heap[i64].new()
	for s in scores {
		if best.len() < 3 {
			best.push(s)
		} else {
			best.push_pop(s)
		}
	}
	print(best.into_sorted())                   // [77, 88, 95]
}
```

| Call | Gives |
|---|---|
| `h.push(v)` | adds `v` |
| `h.pop()` | the first item, taken out; `none` when empty |
| `h.peek()` | a copy of the first item; `none` when empty |
| `h.push_pop(v)` | adds `v`, then takes the first out: never `none` |
| `h.replace(v)` | takes the first out, then adds `v`; `none` when it was empty (and `v` is in) |
| `h.extend(items)` | adds every item |
| `h.retain(keep)` | drops the items for which `keep` is false |
| `h.into_sorted()` | every item in the order `pop` gives; the heap is used up |
| `h.to_array()`, `h.into_array()` | the items as they lie inside: only the first is in its place |
| `for x in h` | every item in order; the heap is used up |

## Deque {#std-collections.deque}

A queue with two ends. For a queue (first in, first out) add with
`push_back` and take with `pop_front`; an array's `remove(0)` moves every
item, a deque moves none.

```mete
const col := @import("std").collections

fn main() {
	let mut q := col.Deque[str].new()
	q.push_back("b")
	q.push_back("c")
	q.push_front("a")
	print(q.to_array())                         // ["a", "b", "c"]
	print(q.front())                            // a
	print(q.get(1))                             // b
	print(q.get(9))                             // none
	print(q.pop_front())                        // a
	print(q.pop_back())                         // c
	print(q.len())                              // 1
}
```

| Call | Gives |
|---|---|
| `q.push_back(v)`, `q.push_front(v)` | adds at an end |
| `q.pop_back()`, `q.pop_front()` | the item at an end, taken out; `none` when empty |
| `q.back()`, `q.front()` | a copy of it; `none` when empty |
| `q.get(i)` | a copy of item `i` from the front; `none` outside (a negative `i` too) |
| `q.set(i, v)` | puts `v` at `i`; false, and nothing changed, outside |
| `q.swap(i, j)` | exchanges two items; an index outside is a panic |
| `q.rotate_left(n)`, `q.rotate_right(n)` | the front `n` items go to the back, or the back ones to the front |
| `q.truncate(n)` | keeps the first `n` |
| `q.contains(v)`, `q.index_of(v)` | for an `Equal` item |
| `q.to_array()`, `q.into_array()` | the items from the front, copied or taken |
| `for x in q` | every item from the front; the deque is used up |

## Set {#std-collections.set}

```mete
const col := @import("std").collections

fn main() {
	let mut seen := col.Set[str].new()
	print(seen.insert("fig"))                   // true
	print(seen.insert("fig"))                   // false
	print(seen.contains("fig"))                 // true
	print(seen.remove("pear"))                  // false

	let a := col.Set[i64].from([1, 2, 3])
	let b := col.Set[i64].from([3, 4])
	let mut both := (a + b).to_array()
	both.sort()
	print(both)                                 // [1, 2, 3, 4]
	print((a - b).len())                        // 2
	print(a.intersection(b).to_array())         // [3]
	print(a.is_subset(a + b))                   // true
	print(a == col.Set[i64].from([3, 2, 1, 1])) // true
}
```

`insert` says whether the item was new and `remove` whether it was there,
so no `contains` is needed before either. `a + b` is `a.union(b)` and
`a - b` is `a.difference(b)`; `symmetric_difference` is the items of one
set only. `is_subset`, `is_superset` and `is_disjoint` compare two sets,
and `==` is true for the same items whatever order they went in.

The items of a `Set` have no order: `to_array` gives them as they lie, and
two runs may differ. Sort the array, or take an `OrderedSet`.

## OrderedMap and OrderedSet {#std-collections.ordered}

A map whose keys are in order: beside `get`, `insert` and `remove` it has
the first and the last key, the nearest key and a range of keys.

```mete
const col := @import("std").collections

fn main() {
	let mut m := col.OrderedMap[str, i64].new()
	print(m.insert("b", 2))                     // none
	print(m.insert("a", 1))                     // none
	print(m.insert("d", 4))                     // none
	print(m.insert("b", 20))                    // 2
	print(m.keys())                             // ["a", "b", "d"]
	print(m.get("b"))                           // 20
	print(m.get("zz"))                          // none
	print(m.first())                            // ("a", 1)
	print(m.last())                             // ("d", 4)
	print(m.floor("c"))                         // b
	print(m.ceiling("c"))                       // d
	print(m.range("a", "d"))                    // [("a", 1), ("b", 20)]
	print(m.range_from("b"))                    // [("b", 20), ("d", 4)]
	for (k, v) in m.entries() {
		print("{k} = {v}")
	}
	print(m.remove("a"))                        // 1
	print(m.pop_first())                        // ("b", 20)
	print(m)                                    // {"d": 4}
}
```

| Call | Gives |
|---|---|
| `m.insert(k, v)` | puts the pair; the value `k` had before, or `none` |
| `m.get(k)`, `m.contains(k)` | a copy of the value, or `none`; is the key there |
| `m.remove(k)` | the value, taken out; `none` when the key is not there |
| `m.first()`, `m.last()` | the pair of the smallest and the largest key; `none` when empty |
| `m.pop_first()`, `m.pop_last()` | the same pair, taken out |
| `m.floor(k)` | the largest key that is `k` or less; `none` when every key is greater |
| `m.ceiling(k)` | the smallest key that is `k` or more; `none` when every key is less |
| `m.range(lo, hi)` | the pairs with `lo <= key < hi`, in order |
| `m.range_from(lo)`, `m.range_to(hi)` | from `lo` on; up to, not including, `hi` |
| `m.keys()`, `m.values()`, `m.entries()` | all of them in the order of the keys, copied |
| `m.retain(keep)` | drops the pairs for which `keep(k, v)` is false |
| `m.split_off(k)` | takes the pairs with a key of `k` or more out into a new map |

A loop goes over `m.entries()`, `m.keys()` or a range: the map itself is
not walked by `for`, and what these give is a copy, so the map may change
inside the loop.

`OrderedSet[K]` is the keys alone: `insert`, `remove`, `contains`, `first`,
`last`, `pop_first`, `pop_last`, `floor`, `ceiling`, `range`, `to_array`
(in order), and the operations of `Set` (`+`, `-`, `union`, `intersection`,
`difference`, `is_subset`, `==`).

```mete
const col := @import("std").collections

fn main() {
	let s := col.OrderedSet[i64].from([5, 1, 3, 1])
	print(s)                                    // {1, 3, 5}
	print(s.floor(4))                           // 3
	print(s.range(1, 5))                        // [1, 3]
}
```

## LruCache {#std-collections.lru}

A map that holds at most as many entries as it was made for. When a new
key needs room, the entry that was used longest ago goes. `get` and `put`
are a use; `peek` and `contains` look without being one.

```mete
const col := @import("std").collections

fn main() {
	let mut cache := col.LruCache[str, i64].new(2)
	cache.put("a", 1)
	cache.put("b", 2)
	print(cache.get("a"))                       // 1
	cache.put("c", 3)
	print(cache.keys())                         // ["c", "a"]
	print(cache.get("b"))                       // none
	print(cache.put("a", 10))                   // 1
	print(cache.entries())                      // [("a", 10), ("c", 3)]
}
```

`put` gives the value the key had before, or `none`; the entry it pushed
out is not given: to see it, take it first with `pop_lru` when
`cache.len() == cache.capacity()`. `pop_lru` gives a `LruEntry` with the
fields `key` and `value`. `touch(k)` is a use without reading the value,
and `resize(n)` changes the capacity, letting the oldest entries go.

`get` takes `mut self`, since it changes the order: a cache that is read
is a `let mut`, and a function that reads it takes it as `mut`.

## BitSet {#std-collections.bitset}

A set of whole numbers that are not negative, a bit each: 64 of them fit
in the room one `i64` takes in a `Set`. It grows to the largest number put
in, so it is for numbers that are small (ids, indexes, days), not for any
`i64`.

```mete
const col := @import("std").collections

fn main() {
	let mut days := col.BitSet.new()
	days.set(3)
	days.set(70)
	print(days.test(3))                         // true
	print(days.test(1000))                      // false
	print(days.count())                         // 2
	print(days.insert(3))                       // false
	print(days)                                 // {3, 70}
	print(days.first())                         // 3
	print(days.next_set(4))                     // 70
	print(days.next_clear(3))                   // 4
	for d in days.iter() {
		print(d)
	}
}
```

`set(i)` puts a number in; `insert(i)` and `remove(i)` do the same and take
one out, and say whether the set changed. `flip(i)` turns a bit over, and
`clear()` empties the set. `union_with`, `intersect_with`, `difference_with` and
`symmetric_difference_with` change the set; `union`, `intersection`,
`difference`, `symmetric_difference`, `a + b` and `a - b` make a new one.
`to_array` and `iter` give the numbers in ascending order.

## Functions over arrays {#std-collections.array}

An array has its own methods (`sort`, `contains`, `join`, `append`, `pop`,
`insert`, `remove`: [arrays](#slice-methods)). The rest are functions
here, which take the array first. One that reads takes a slice, so a
dynamic array is passed as `xs[..]`; one that changes it takes the dynamic
array itself.

```mete
const col := @import("std").collections

fn main() {
	let xs: [..]i64 = [1, 2, 3, 4, 5]
	print(col.map(xs[..], fn(x: i64) -> str { "<{x}>" }))           // ["<1>", "<2>", "<3>", "<4>", "<5>"]
	print(col.filter(xs[..], fn(x: i64) -> bool { x % 2 == 1 }))    // [1, 3, 5]
	print(col.fold(xs[..], 0, fn(a: own i64, x: i64) -> i64 { a + x }))  // 15
	print(col.sum(xs[..]))                                          // 15
	print(col.chunks(xs[..], 2))                                    // [[1, 2], [3, 4], [5]]
	print(col.windows(xs[..], 4))                                   // [[1, 2, 3, 4], [2, 3, 4, 5]]
	print(col.find(xs[..], fn(x: i64) -> bool { x > 3 }))           // 4
	print(col.position(xs[..], fn(x: i64) -> bool { x > 3 }))       // 3

	let words: [..]str = ["bb", "a", "cc", "a"]
	print(col.unique(words[..]))                                    // ["bb", "a", "cc"]
	print(col.count(words[..], fn(w: str) -> bool { w == "a" }))    // 2
	print(col.zip(xs[..], words[..]))                               // [(1, "bb"), (2, "a"), (3, "cc"), (4, "a")]
}
```

A sorted array is searched in logarithmic time:

```mete
const col := @import("std").collections

fn main() {
	let xs: [..]i64 = [1, 3, 5, 8]
	print(col.binary_search(xs[..], 8))         // 3
	print(col.binary_search(xs[..], 4))         // none
	print(col.lower_bound(xs[..], 4))           // 2
	print(col.upper_bound(xs[..], 5))           // 3
	print(col.merge(xs[..], [2, 4][..]))        // [1, 2, 3, 4, 5, 8]
}
```

`lower_bound` is the place where the key would go in to keep the order
(the first item that is not less); `upper_bound` is the place after the
last item equal to it. On an array that is not sorted all three give an
answer that means nothing: `is_sorted` checks.

An item of a dynamic array cannot be moved out by `xs[i]`; these take one
out and leave the array whole:

```mete
const col := @import("std").collections

fn main() {
	let mut xs: [..]str = ["a", "b", "c", "d"]
	let first := col.take(xs, 0)
	print("{first} {xs}")                       // a ["b", "c", "d"]
	let b := col.swap_take(xs, 0)
	print("{b} {xs}")                           // b ["d", "c"]
	let old := col.replace(xs, 0, "x")
	print("{old} {xs}")                         // d ["x", "c"]
}
```

`take` keeps the order and moves every later item; `swap_take` puts the
last item into the hole, in constant time.

| Group | Functions |
|---|---|
| Looking | `contains`, `index_of`, `last_index_of`, `find`, `position`, `any`, `all`, `count`, `starts_with`, `ends_with` |
| Sorted arrays | `binary_search`, `lower_bound`, `upper_bound`, `partition_point`, `is_sorted`, `is_sorted_by`, `merge` |
| Smallest and largest | `min_of`, `max_of`, `min_by`, `max_by`, `select_nth` |
| Numbers | `sum`, `product` |
| A new array | `map`, `filter`, `fold`, `chunks`, `windows`, `zip`, `unzip`, `concat`, `repeat`, `unique`, `group_by` |
| In place | `swap`, `reverse`, `rotate_left`, `rotate_right`, `dedup`, `retain`, `partition` |
| Taking out | `take`, `swap_take`, `replace`, `exchange` |

`dedup` drops an item equal to the one before it, so it removes every
double from a sorted array only; `unique` keeps the first of each wherever
they are, and needs `Hashable` items. `group_by` gives a map from the key
to the items that have it. `select_nth(xs, n)` puts at `n` the item a sort
would, in linear time: the median without the sort.

## Printing {#std-collections.print}

A container is written as the built-in one it is nearest to, a string
inside it in quotes:

```mete
const col := @import("std").collections

fn main() {
	print(col.Deque[str].from(["a", "b"]))              // ["a", "b"]
	print(col.Heap[i64].from([5, 1, 3]))                // [1, 5, 3]
	print(col.Set[i64].from([7]))                       // {7}
	print(col.OrderedSet[str].from(["q", "p"]))         // {"p", "q"}
	print(col.OrderedMap[str, i64].from([("a", 1)]))    // {"a": 1}
	print(col.BitSet.from([3, 70]))                     // {3, 70}
	let mut cache := col.LruCache[str, i64].new(2)
	cache.put("a", 1)
	cache.put("b", 2)
	print(cache)                                        // {"b": 2, "a": 1}
	print(col.Set[i64].new())                           // {}
}
```

A `Deque` is written from the front, a `Heap` as its items lie inside (the
first is the top, the rest in no order: `into_sorted` for the order), a
`Set` in no particular order, an `LruCache` from the most recently used.

A container of items that have no text form (a function, a struct that
holds one) has none either ([generics](#generics.format)): the program
builds and the container works; writing it into a string is the error.

## Edge cases {#std-collections.edges}

| Case | What happens |
|---|---|
| `pop`, `peek`, `first`, `last`, `front`, `back` of an empty container | `none` |
| `Deque.get(i)` outside, `OrderedMap.get(k)` of no such key | `none` |
| `Deque.swap(i, j)` outside | panic: "Deque.swap: index out of range" |
| `LruCache.new(0)`, `resize(0)` | panic: "LruCache: the capacity must be at least 1" |
| `BitSet.set(-1)` | panic: "BitSet.set: a negative bit"; `test(-1)` is false |
| `BitSet.test(i)` beyond what was ever set | false |
| `Set.from` of an array with doubles | each once |
| `OrderedMap.from` of pairs with the same key | the later pair stays |
| `range(lo, hi)` with `lo >= hi` | empty |
| `col.take(xs, i)`, `col.swap(xs, i, j)` outside | panic: an index out of bounds |
| `col.chunks(xs, 0)`, `col.windows(xs, 0)` | panic: "collections.chunks: a size of 0" |
| `col.chunks` when the size does not divide the length | the last chunk is shorter |
| `col.windows(xs, n)` with `n` over the length | `[]` |
| `col.zip` of arrays of two lengths | as many pairs as the shorter has |
| `col.sum` and `col.product` of no items | 0 and 1 |
| `col.min_of`, `col.max_of`, `col.find` of no items | `none` |
| `col.rotate_left(xs, n)` with `n` over the length | `n` wraps round the length |
| `col.select_nth(xs, n)` outside | panic: "collections.select_nth: index 9 of 3 items" |
| `"{q}"` of a container whose items have no text form | a compile error at the string, E0021 "has no text form"; the container itself builds and works |
| a container changed while a `for` walks it | cannot be written: `for x in heap` and `for x in deque` use the container up, the others walk a copy |

```mete
const col := @import("std").collections

fn main() {
	let mut h := col.Heap[i64].new()
	print(h.pop())                              // none
	print(h.replace(1))                         // none
	print(h.push_pop(7))                        // 1
	let xs: [..]i64 = [1, 2, 3]
	print(col.windows(xs[..], 9))               // []
	print(col.zip(xs[..], ["a"][..]))           // [(1, "a")]
	let none_of: [..]i64 = []
	print(col.sum(none_of[..]))                 // 0
	print(col.product(none_of[..]))             // 1
	print(col.min_of(none_of[..]))              // none
	print(col.OrderedSet[i64].from([1, 5]).range(5, 1))   // []
	// print(col.chunks(xs[..], 0))             // PANIC: collections.chunks: a size of 0
	// let c := col.LruCache[str, i64].new(0)   // PANIC: LruCache: the capacity must be at least 1
	let mut bits := col.BitSet.new()
	// bits.set(-1)                             // PANIC: BitSet.set: a negative bit
	print(bits.test(-1))                        // false

	let mut ys: [..]i64 = [1, 2, 3]
	col.rotate_left(ys, 4)
	print(ys)                                   // [2, 3, 1]
	// col.select_nth(ys, 9)                    // PANIC: collections.select_nth: index 9 of 3 items
	// print(col.take(ys, 7))                   // PANIC: out of bounds
	// col.swap(ys, 0, 7)                       // PANIC: out of bounds
	let mut q := col.Deque[i64].from([1, 2])
	// q.swap(0, 5)                             // PANIC: Deque.swap: index out of range
	print(q.set(5, 0))                          // false
	print(col.OrderedMap[str, i64].from([("a", 1), ("a", 2)]))    // {"a": 2}
	print(col.Set[i64].from([4, 4, 4]).len())   // 1
}
```

## Not here {#std-collections.not}

| Looked for | Is |
|---|---|
| `Vec`, `ArrayList`, `list` | the array `[..]T` ([arrays](#arrays.dynamic)) |
| `HashMap`, `dict`, `Map` | the map `map[K]V` ([map](#map)) |
| `HashSet`, `set()` | `col.Set[K]` |
| `BTreeMap`, `TreeMap`, `SortedDict` | `col.OrderedMap[K, V]` |
| `PriorityQueue`, `BinaryHeap`, `heapq` | `col.Heap[T]`; the largest first with `new_max` |
| `VecDeque`, `ArrayDeque`, `deque`, a queue | `col.Deque[T]` |
| a stack | the array: `append` and `pop` |
| a linked list | `col.Deque[T]`, or the array |
| `xs.map(f)`, `xs.filter(f)`, `xs.iter().sum()` | functions: `col.map(xs[..], f)`, `col.filter(xs[..], f)`, `col.sum(xs[..])` |
| `col.map(xs, f)` with a dynamic array | a slice of it: `xs[..]` |
| `xs.reverse()`, `xs.swap(i, j)` | `col.reverse(xs)`, `col.swap(xs, i, j)` |
| `sorted(xs)`, `xs.sort(key)` | the array's own `xs.sort()` and `xs.sort_by(cmp)` |
| `while let x := h.pop() { }` | `for x in h { }`, or `while true` with `let x := h.pop() else { break }` |
| a comparison function for a heap | the item's `cmp`: wrap the item in a struct that has the order wanted |
| `for k, v in ordered_map` | `for (k, v) in m.entries()` |
| `Heap[i64].new_min()` | `new()` is the smallest first |
| an iterator chain that makes no array between its steps | each function makes its array; a plain loop where that costs |
| a set or a deque many tasks share | a `Mutex` around it ([concurrency](#concurrency)) |
