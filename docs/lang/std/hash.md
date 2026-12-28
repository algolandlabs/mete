# std.hash {#std-hash}

`std.hash` is fast hashes and checksums: to put things into tables and to
notice damage. None of them stops a person who wants to deceive: that is
[std.crypto](#std-crypto). `mete doc std.hash` lists every item.

```mete
const hash := @import("std").hash

fn main() {
	let data := "123456789".bytes()
	print("{hash.crc32(data, 0):x}")            // cbf43926
	print("{hash.xxh64(data, 0):x}")            // 8cb841db40e6ae83
	print(hash.hash_of("a") == hash.hash_of("a"))       // true
}
```

| You want | Take |
|---|---|
| a key of your own type in a `map` | nothing: numbers, strings, tuples and plain structs have it; else a `hash` method made with `hash.hash_of` and `hash.combine` ([maps](#map)) |
| the checksum a format asks for | `crc32` (zip, png, gzip), `crc32c`, `crc64_ecma` (xz), `adler32` (zlib) |
| a number for a large text, the same on every machine | `xxh64(data, seed)`; `fnv1a_64` for short ones |
| a table whose keys come from strangers | `siphash13(k0, k1, data)` with keys from `hash.seed()` |

Data in pieces goes through `Xxh64.new(seed)`, `Fnv.new64a()`,
`Crc32.new(hash.IEEE)`, `SipHasher.new13(k0, k1)`: `write`, then `sum64()`.
The functions `crc32` and `adler32` go on from the number they gave
before; begin with 0 and with 1.

```mete
const hash := @import("std").hash

struct Point {
	x: i64
	y: i64
	label: str

	// Two points are one key when they are at one place.
	pub fn eq(self, o: Point) -> bool { self.x == o.x and self.y == o.y }

	pub fn hash(self) -> u64 {
		hash.combine(hash.hash_of(self.x), hash.hash_of(self.y))
	}
}

fn main() {
	let mut seen: map[Point]i64 = {}
	seen[Point{x: 1, y: 2, label: "a"}] = 10
	print(seen[Point{x: 1, y: 2, label: "b"}])  // 10
}
```

## Edge cases {#std-hash.edges}

| Case | What happens |
|---|---|
| `hash_of` kept in a file | do not: it may be another number in another version; `xxh64` never changes |
| `combine(a, b)` and `combine(b, a)` | two different numbers |
| two values with one hash | will happen: compare the values too |

## Not here {#std-hash.not}

| Looked for | Is |
|---|---|
| SHA-256, MD5, BLAKE3, HMAC | `std.crypto` |
| `hash(x)` | `hash.hash_of(x)` |
| MurmurHash, CityHash | `xxh64` |
