# Tutorial: lists and maps {#tutorial-lists}

## Many values in a row {#tutorial-lists.array}

`[..]i64` is a list of whole numbers that can grow:

```mete
fn main() {
	let mut sums: [..]i64 = []
	sums.append(4500)
	sums.append(12_000)
	sums.append(800)
	print(len(sums))                            // 3
	print(sums[0])                              // 4500
	sums.sort()
	print(sums)                                 // [800, 4500, 12000]
}
```

The first item is number 0. An index that is not there stops the program with
a message; it never reads something else. (The last line here is a comment:
take its first `//` away and see.)

```mete
fn main() {
	let sums := [4500, 12_000]
	let i := len(sums)
	print(i)                                    // 2
	// print(sums[i])  // PANIC: index 2 is out of bounds
}
```

`[4500, 12_000]` has two items and stays so. For one that grows, write the type
as above, or `[..][4500, 12_000]`.

## Walking over a list {#tutorial-lists.for}

```mete
fn sum(xs: []i64) -> i64 {
	let mut total := 0
	for x in xs {
		total += x
	}
	total
}

fn main() {
	let names := ["bread", "bus"]
	for i, name in names {
		print("{i + 1}. {name}")                // 2. bus
	}
	let mut sums: [..]i64 = [4500, 2000]
	sums.append(1000)
	print(sum(sums))                            // 7500
	print(sum(sums[1..]))                       // 3000
}
```

`[]i64` in the parameter takes any list of `i64`, whatever its kind, without
copying it. `sums[1..]` is the part from item 1 on.

## Values by a key {#tutorial-lists.map}

```mete
fn main() {
	let mut by_kind: map[str]i64 = {}
	by_kind["food"] = 4500
	by_kind["bus"] = 2000
	by_kind["food"] += 1500
	print(by_kind["food"])                      // 6000
	print("rent" in by_kind)                    // false
	print(by_kind.get("rent", default: 0))      // 0
	for kind, sum in by_kind {
		print("{kind}: {sum}")                  // bus: 2000
	}
}
```

`by_kind["rent"]` would stop the program: that key is not there. `get` with a
`default` is for when you do not know. A map keeps the order in which the keys
came.

## Try it {#tutorial-lists.try}

Count how often each word is in `"olma nok olma anor nok olma"`, and print the
words with their numbers.

Next: [your own types](#tutorial-types). The rules in full:
[arrays](#arrays), [maps](#map).
