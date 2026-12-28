# Maps {#map}

Level: beginner. Read first: [arrays](#arrays).

`map[K]V` holds values by key. `m[k]` reads (a panic when the key is
missing), `m[k] = v` inserts or updates, `k in m` asks, `len(m)` counts
the entries, `for k, v in m` visits them.

Keys are copied into the map. A key is an integer, `bool`, `char`, `str`,
a tuple of keys, a `Hashable` struct or a dynamic array of keys. A float
key is a compile error.

## Literals {#map.literals}

A map literal is `{key: value, ...}`. A map keeps insertion order and
lives on the heap. `let m: map[K]V` with no value is an empty map.

```mete
fn main() {
	let mut ages := {"ali": 30, "vali": 25}
	let mut empty: map[str]f64
	let ids: map[i32]str = {1: "one"}
	ages["sami"] = 41
	ages["ali"] = 31
	print(ages["ali"])                  // 31
	print(len(empty))                   // 0
	print(ids[1])                       // one
	// print(ages["nobody"])            // PANIC: key "nobody" not found
	print("ali" in ages)                // true
	print(not "x" in ages)              // true
	ages.remove("vali")
	for name, years in ages {
		print("{name} is {years}")
	}
	for name in ages {
		print(name)
	}
}
```

`for k in m` gives the keys only. `in` binds like a comparison, so
`not k in m` is `not (k in m)`; there is no `not in` operator.

## Keys {#map.keys}

A dynamic array key (`map[[..]u8]i64`) is copied in, so changing the
array afterwards leaves the key alone. Floats cannot be keys, because
`NaN != NaN`; an enum neither: use its name (`"{color}"`) or, with whole
numbers written for its variants, the number.

```mete
fn main() {
	let words := ["a", "b", "a", "c", "a"]
	let mut counts: map[str]i64
	for w in words {
		counts[w] = counts.get(w, default: 0) + 1
	}
	print(counts["a"])                  // 3
	// let bad: map[f64]str            // ERROR: f64 cannot be a map key (NaN != NaN)
}
```

`m.get` gives a copy. `m[k]` of a value that holds an array or a map
must be `.clone()`d to be kept.

## get {#map.get}

    m.get(k) -> ?V
    m.get(k, default: d) -> V

The value at `k`, never a panic: `none` when the key is missing, or `d`
when a default is given. It is a copy: changing it leaves the map alone.

```mete
fn main() {
	let mut ages: map[str]i64
	ages["ali"] = 20
	print(ages.get("ali"))                  // 20
	print(ages.get("vali"))                 // none
	print(ages.get("vali", default: 0))     // 0
}
```

## remove {#map.remove}

    m.remove(k)

Removes the entry of `k`; nothing happens when there is none. It gives
nothing back.

## clear {#map.clear}

    m.clear()

No entries left.

```mete
fn main() {
	let mut m: map[str]i64
	m["a"] = 1
	m["b"] = 2
	m.remove("a")
	print(len(m))               // 1
	m.clear()
	print(len(m))               // 0
}
```

## Edge cases {#map.edges}

```mete
fn main() {
	let mut m: map[str]i64 = {}
	m["b"] = 1
	m["a"] = 2
	m["b"] = 3                          // keeps its place
	print(m)                            // {"b": 3, "a": 2}
	m.remove("none")                    // not there: nothing
	m.remove("b")
	m["b"] = 4                          // now the last
	print(m)                            // {"a": 2, "b": 4}
	print(m.get("x"))                   // none
	let mut lists: map[str][..]i64 = {}
	for w in ["x", "y", "x"] {
		if not w in lists { lists[w] = [] }
		lists[w].append(len(lists[w]))  // changes the list in its place
	}
	print(lists)                        // {"x": [0, 1], "y": [0]}
	for k in m.clone() {                // a copy, to change the map while walking
		if m[k] == 4 { m.remove(k) }
	}
	print(len(m))                       // 1
	let grid := {(0, 1): "a"}           // a tuple is a key
	print(grid[(0, 1)])                 // a
}
```

## Not here {#map.not}

| Looked for | In Mete |
|---|---|
| `m.keys()`, `m.values()` | `for k in m`, `for k, v in m` |
| `m.has(k)`, `contains_key` | `k in m` |
| `m.entry(k).or_insert(v)`, `setdefault` | `if not k in m { m[k] = v }` |
| `a == b` of two maps | `len(a) == len(b)`, then each key of `a` looked up in `b` |
| a map in the order of its keys | `std.collections.OrderedMap`; or the keys in a list, sorted |
| a set | `std.collections.Set[T]` |
| a float as a key | its text, or a whole number of steps |
