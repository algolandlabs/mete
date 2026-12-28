# std.uuid {#std-uuid}

`std.uuid` makes and reads UUIDs. `mete doc std.uuid` lists every item.

```mete
const uuid := @import("std").uuid

fn main() -> ! {
	let id := uuid.v7()
	print(len("{id}"))                          // 36
	print(id.version())                         // 7
	print(try uuid.parse("6BA7B8109DAD11D180B400C04FD430C8"))    // 6ba7b810-9dad-11d1-80b4-00c04fd430c8
}
```

| You want | Take |
|---|---|
| the key of a row, an id that sorts by time (to the millisecond) | `uuid.v7()` |
| an id that tells nothing, not even when | `uuid.v4()` |
| the same id for the same name, always | `uuid.v5(uuid.NAMESPACE_URL, name)` |
| many ids in one millisecond, each after the last | `uuid.V7Generator.new()`, `next()` |

`"{id}"` is the usual text; `id.simple()` has no hyphens, `id.bytes` is
the 16 bytes. A `Uuid` compares, sorts, and is a key of a `map`.

`uuid.parse` takes the text with hyphens, without them, in braces and
with `urn:uuid:`, in any case of letters. Anything else is a `UuidError`:

```mete
const uuid := @import("std").uuid

fn main() {
	print(uuid.parse("nope"))                   // UuidError.InvalidLength(len: 4)
	print(uuid.is_valid("nope"))                // false
	print(uuid.nil().is_nil())                  // true
}
```

A UUID is no secret: for a token in a link take
`std.crypto.random.token(32)`.
