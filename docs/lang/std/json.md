# std.encoding.json {#std-json}

`std.encoding.json` reads and writes JSON. A text becomes a struct of
yours in one call (`json.decode`), or a tree to look into (`json.parse`
gives a `json.Value`); a value of yours becomes a text in one call
(`json.stringify`). The text is UTF-8. `mete doc std.encoding.json` lists
every item.

```mete
const json := @import("std").encoding.json

struct User {
	name: str
	age: i64
	tags: [..]str
	email: ?str
}

fn main() -> ! {
	let text := "\{\"name\": \"Ali\", \"age\": 21, \"tags\": [\"a\", \"b\"]\}"
	let user := try json.decode[User](text)
	print(user.name)                            // Ali
	print(user.tags)                            // ["a", "b"]
	print(user.email)                           // none
	print(json.stringify(user))                 // {"name":"Ali","age":21,"tags":["a","b"],"email":null}
}
```

A text that comes from a file is read first: `try fs.read_string(path)`
([std.fs](#std-fs)).

## Into a type {#std-json.decode}

`json.decode[T](text)` gives a `T` or an error. What a type takes:

| The type | Takes | Does not take |
|---|---|---|
| `i8` … `i64`, `u8` … `u64`, `i128`, `u128` | a whole number in the type's range | `3.0`, `"3"`, a number outside the range |
| `f32`, `f64` | any number, `3` too | a string |
| `bool` | `true`, `false` | `0`, `1`, `"true"` |
| `str` | a string | a number |
| `char` | a string of one character | a longer string |
| an enum without fields | a string that is a variant's name: `"Admin"` | another string, a number |
| `[..]T`, `[N]T` | an array of what `T` takes (`[N]T`: of `N` items) | an object |
| `map[str]V` | an object | an array |
| `?T` | `null`, or what `T` takes | |
| a struct | an object: each field from the key of its name | an array |
| `json.Value` | anything, kept as the tree | |

A field that has no key gets its default: `done: bool = false` is `false`.
Without a default an optional field is `none`, and any other is an error.
`null` is a value, not a missing key: it makes an optional field `none`, and
does not fit another, with a default or without. A key that no field has is
passed over. A tuple and an enum with fields are not
read: the program does not compile, and the error says which type.

```mete
const json := @import("std").encoding.json

enum Role {
	Admin
	Guest
}

struct Account {
	id: u64
	role: Role
	limits: map[str]i64
	note: ?str
	active: bool = true
}

fn main() -> ! {
	let a := try json.decode[Account]("\{\"id\": 18446744073709551615, \"role\": \"Guest\", \"limits\": \{\"mb\": 5\}, \"more\": 1\}")
	print(a.id)                                 // 18446744073709551615
	print(a.role)                               // Role.Guest
	print(a.limits)                             // {"mb": 5}
	print(a.active)                             // true

	print(json.decode[Account]("\{\"id\": \"7\", \"role\": \"Guest\", \"limits\": \{\}\}"))
	// DecodeError.Mismatch(path: ".id", expected: "u64", found: "string")
	print(json.decode[Account]("\{\"id\": 7, \"limits\": \{\}\}"))
	// DecodeError.Missing(path: ".role")
	print(json.decode[[..]i8]("[1, 300]"))
	// DecodeError.Mismatch(path: "[1]", expected: "i8", found: "300")
}
```

`decode` fails with one of two errors: a `json.Error` when the text is not
JSON ([below](#std-json.errors)), a `json.DecodeError` when it is and does
not fit the type. `Mismatch` and `Missing` carry the `path` of the place,
written as the fields and indexes that lead to it: `.users[2].age`.

## Into a tree {#std-json.parse}

`json.parse(text)` gives a `json.Value` for a text whose shape is not
known ahead, or of which a part is wanted.

```mete
const json := @import("std").encoding.json

fn main() -> ! {
	let doc := try json.parse("\{\"name\": \"Ali\", \"age\": 21, \"tags\": [\"a\", \"b\"], \"address\": \{\"city\": \"Tashkent\"\}\}")
	print(doc.get_str("name"))                  // Ali
	print(doc.get_i64("age"))                   // 21
	print(doc.get_str("age"))                   // none
	print(doc.get_str("phone"))                 // none
	print(doc.has("tags"))                      // true
	print(doc.keys())                           // ["name", "age", "tags", "address"]

	let city := doc.pointer("/address/city") else json.Value.Null
	print(city.as_str())                        // Tashkent
	let tag := doc.pointer("/tags/1") else json.Value.Null
	print(tag.as_str())                         // b
	print(doc.pointer("/tags/9") == none)       // true

	let tags := doc.get("tags") else json.Value.Null
	print(tags.len())                           // 2
	if let json.Value.Array(items) := tags {
		for t in items {
			print(t.as_str())
		}
	}
}
```

A `Value` is one of `Null`, `Bool`, `Int`, `UInt`, `Float`, `Str`, `Array`
and `Object`; `v.kind()` names it ("null", "bool", "int", "float",
"string", "array", "object").

| Call | Gives |
|---|---|
| `v.get_str(key)`, `get_i64`, `get_u64`, `get_f64`, `get_bool` | the field of an object as that type; `none` when there is no such key, the value is of another kind, or `v` is no object |
| `v.get(key)`, `v.at(i)` | a copy of a field or an item as a `Value`; `none` when there is none |
| `v.pointer("/a/0/b")` | the value a path leads to (RFC 6901): keys and indexes after `/`; `""` is `v` itself; `none` when the path leads nowhere |
| `v.as_str()`, `as_i64`, `as_u64`, `as_f64`, `as_bool` | the value as that type, or `none` |
| `v.is_null()`, `v.has(key)`, `v.keys()`, `v.len()` | `len` is the items of an array or the fields of an object, 0 for the rest |
| `v.equals(w)` | the same value: `1` equals `1.0`, the order of an object's keys does not count |

The readers do not turn one kind into another: `as_i64` of `3.5` or of
`"3"` is `none`, and `as_f64` of `3` is `3.0`.

A field that is `null` and a field that is missing differ: `has` is true
for the first, `get` gives `Value.Null` for it and `none` for the second;
`get_str` and the others give `none` for both.

`get`, `at` and `pointer` copy what they give. In a loop over a large
array, match the array once (`if let json.Value.Array(items) := v`) and
walk `items`.

## Numbers {#std-json.numbers}

| The text | Is read as |
|---|---|
| a whole number in the range of an `i64` | `Int` |
| a whole number above it, up to 18446744073709551615 | `UInt`: `as_u64` reads it, `as_i64` gives `none` |
| any other number: a fraction, an exponent, a whole number past those | `Float`, the nearest `f64` |
| `1.0`, `1e3` | `Float`, though whole: the text decides |
| a number too large for an `f64` (`1e400`) | `Error.BadNumber` |
| `NaN`, `Infinity`, `0x10`, `+1`, `.5`, `01` | errors: JSON has none of them |

Written, a float always has its point (`1.0`), so it is read back as a
float; a float that is not a number or is infinite is written as `null`.
A `u64`, an `i128` or a `u128` is written whole while it fits a `u64`, and
as the nearest float past that.

```mete
const json := @import("std").encoding.json

fn main() -> ! {
	let v := try json.parse("[9223372036854775807, 9223372036854775808, 18446744073709551616, 1.0]")
	print(json.encode(v))                       // [9223372036854775807,9223372036854775808,18446744073709552000.0,1.0]
	let second := v.at(1) else json.Value.Null
	print(second.as_i64())                      // none
	print(second.as_u64())                      // 9223372036854775808
	print(json.stringify(0.1 + 0.2))            // 0.30000000000000004
	let zero := 0.0
	print(json.stringify(1.0 / zero))           // null
}
```

## Writing {#std-json.write}

| Call | Writes |
|---|---|
| `json.stringify(x)` | any value of yours, on one line without spaces |
| `json.stringify_pretty(x)` | the same, indented by two spaces |
| `json.encode(v)`, `json.pretty(v)` | a `Value`, the two ways |
| `json.encode_with(v, json.WriteOptions{...})` | a `Value` with options |
| `json.encode_lines(values)` | each `Value` on a line of its own (JSON Lines) |
| `json.to_value(x)` | no text: the `Value` of a value of yours, to change before writing |

A struct is written field by field in the order of its declaration, a map
in the order its keys went in, `none` as `null`, an enum without fields as
its variant's name, a `char` as a string. What `stringify` cannot write (a
function, a pointer) is a compile error that says so.

```mete
const json := @import("std").encoding.json

struct Point {
	x: i64
	y: i64
	label: ?str
}

fn main() {
	let p := Point{x: 1, y: 2, label: none}
	print(json.stringify(p))                    // {"x":1,"y":2,"label":null}
	print(json.stringify([p.x, p.y]))           // [1,2]
	print(json.stringify({"b": 1, "a": 2}))     // {"b":1,"a":2}
	print(json.stringify("tab\there, \"quoted\", é"))    // "tab\there, \"quoted\", é"

	let v := json.to_value({"b": 1, "a": 2})
	print(json.encode_with(v, json.WriteOptions{sort_keys: true}))     // {"a":2,"b":1}
	print(json.encode_with(json.to_value("é <b>"), json.WriteOptions{ascii: true, escape_html: true}))
	// "\u00e9 \u003cb\u003e"
}
```

| `WriteOptions` | Default | Does |
|---|---|---|
| `indent` | `""` | not empty: an item a line, indented by this text a level, a space after `:` |
| `sort_keys` | `false` | writes every object's keys in sorted order |
| `ascii` | `false` | writes every character past ASCII as `\uXXXX` |
| `escape_html` | `false` | writes `<`, `>` and `&` as `\u003c`, `\u003e`, `\u0026`: safe inside a page's `<script>` |

A field with `none` is written as `null`, not left out. To leave it out,
take the tree, delete the key and write that: `let mut v :=
json.to_value(p)`, `v.delete("label")`, `json.encode(v)`.

## Building and changing a tree {#std-json.build}

```mete
const json := @import("std").encoding.json

fn main() -> ! {
	let mut o := json.Value.Object({})
	o.insert("id", json.Value.Int(7))
	o.insert("tags", json.Value.Array([json.Value.Str("a"), json.Value.Null]))
	print(json.encode(o))                       // {"id":7,"tags":["a",null]}
	print(o.delete("id"))                       // Value.Int(n: 7)
	print(o.delete("id"))                       // none

	let patch := try json.parse("\{\"tags\": null, \"n\": 2\}")
	print(json.encode(o.merge(patch)))          // {"n":2}
}
```

`insert`, `append` and `delete` change the value; `set`, `push` and
`remove` give a changed copy and leave the value as it was. All six are
for an object or an array, and panic on a value of another kind. `merge`
is JSON Merge Patch (RFC 7386): a `null` in the patch removes the key, an
object goes deeper, anything else replaces.

## Many values in one text {#std-json.stream}

`json.parse` wants one value and nothing after it. A text of many values
(JSON Lines: a value a line) is read by a `Decoder`:

```mete
const json := @import("std").encoding.json

fn main() -> ! {
	let mut d := json.Decoder.new("\{\"n\": 1\}\n\{\"n\": 2\}\n")
	let mut sum := 0
	while d.more() {
		let v := try d.read()
		sum += v.get_i64("n") else 0
	}
	print(sum)                                  // 3
}
```

`d.read_all()` gives them all as an array. The values need no line break
between them: spaces of any kind, or none where the values tell
themselves apart.

## Looser input {#std-json.options}

`json.parse` is strict. `json.parse_with(text, json.ParseOptions{...})`
and `json.Decoder.with(text, options)` take:

| `ParseOptions` | Default | Does |
|---|---|---|
| `allow_comments` | `false` | `// to the end of the line` and `/* ... */` wherever a space may be |
| `allow_trailing_commas` | `false` | a comma before `]` or `}` |
| `duplicate_keys` | `DuplicateKeys.Last` | a key written twice: `Last` keeps the last value, `First` the first, `Reject` is `Error.DuplicateKey` |
| `max_depth` | 128 | arrays and objects nested deeper are `Error.TooDeep` |

```mete
const json := @import("std").encoding.json

fn main() -> ! {
	let v := try json.parse_with("// settings\n[1, 2,]", json.ParseOptions{allow_comments: true, allow_trailing_commas: true})
	print(json.encode(v))                       // [1,2]
	let twice := try json.parse("\{\"a\": 1, \"a\": 2\}")
	print(json.encode(twice))                   // {"a":2}
	print(json.parse_with("\{\"a\": 1, \"a\": 2\}", json.ParseOptions{duplicate_keys: json.DuplicateKeys.Reject}))
	// Error.DuplicateKey(line: 1, col: 10, key: "a")
}
```

## Errors {#std-json.errors}

Every `json.Error` carries `line` and `col`, both from 1; `col` counts
bytes.

| Error | The text | Where it points |
|---|---|---|
| `UnexpectedEnd` | ends inside a value, or is empty | the end |
| `Unexpected(found, expected)` | has a character that cannot be there: `[1 2]`, `{'a': 1}`, `[1, 2,]`, a comment | that character; `expected` says what could be there |
| `BadNumber` | `01`, `1.`, `-`, `1e`, `1e400` | the number, or the place where a digit is missing |
| `BadEscape` | `"\x41"`, a `\u` without four hex digits | the backslash |
| `LoneSurrogate` | `"\ud83d"` without its other half | the escape |
| `ControlCharacter` | a raw tab or line break inside a string | that character |
| `TooDeep` | nests past `max_depth` | the bracket that goes too deep |
| `TrailingData` | goes on after the value: `{"a": 1} x` | the first character after it |
| `DuplicateKey(key)` | has a key twice, with `Reject` | the second key |

```mete
const json := @import("std").encoding.json

fn check(text: str) -> str {
	let v := json.parse(text) else |e| {
		return match e {
			Unexpected(line, col, found, expected) => "{line}:{col}: found `{found}`, expected {expected}"
			UnexpectedEnd(line, col) => "{line}:{col}: the text ends too early"
			_ => "{e}"
		}
	}
	"ok: {v.kind()}"
}

fn main() {
	print(check("[1, 2]"))                      // ok: array
	print(check("[1, 2,]"))                     // 1:7: found `]`, expected a value
	print(check("[1 2]"))                       // 1:4: found `2`, expected `,` or `]`
	print(check("\{\"a\": "))                   // 1:7: the text ends too early
	print(check("[01]"))                        // Error.BadNumber(line: 1, col: 2)
	print(json.valid("\{'a': 1\}"))             // false
}
```

## Edge cases {#std-json.edges}

| Case | What happens |
|---|---|
| an empty text, or only spaces | `Error.UnexpectedEnd` |
| a text that is one number, one string, `null` | read: any value may be the whole text |
| a key twice | the last value, at the first one's place (`ParseOptions` changes it) |
| the order of an object's keys | kept: written back as read |
| `"\ud83d\ude00"`, `"\u00e9"` | read as the characters; written back as UTF-8, not as escapes |
| a byte order mark at the start | passed over |
| single quotes, keys without quotes | errors |
| `get` of a `null` field, of a missing field | `Value.Null`; `none` |
| `as_i64` of `3.0` | `none`: the text made it a float |
| `v.insert(k, x)` on a value that is no object | a panic |
| a struct's field named by a word JSON cannot hold | every name a field can have is a key |
| a key that is no field's name (`"user-name"`) | not read by `decode`: read the tree, `doc.get_str("user-name")` |
| `decode` of `{"n": 3.0}` into an `i64` field | `DecodeError.Mismatch`, found "float" |
| `decode` of `null` into a field that is not optional | `DecodeError.Mismatch`, found "null" |

## Not here {#std-json.not}

| Looked for | Is |
|---|---|
| `JSON.parse`, `json.loads`, `serde_json::from_str` | `json.parse(text)` for a tree, `json.decode[T](text)` for a type |
| `JSON.stringify`, `json.dumps`, `to_string` | `json.stringify(x)`; indented: `json.stringify_pretty(x)` |
| `doc["a"]["b"]`, `doc.a.b` | `doc.pointer("/a/b")`, or `doc.get("a")` and `get_str("b")` |
| `#[serde(rename)]`, a tag on a field | the field's name is the key; for another key read the tree |
| `#[serde(default)]`, a default for a missing field | the field's own default: `done: bool = false` |
| `skip_serializing_if`, leaving `none` out | `to_value`, `delete(key)`, `encode` |
| an enum with fields, a tuple | not written by `decode`: read the tree and build the value |
| a date, bytes | a string in the text: `time` and `base64` read it ([std.time](#std-time)) |
| a number kept as its text (a decimal, money) | a string in the text; a number is an `Int`, a `UInt` or an `f64` |
| reading from a file or a socket as it comes | the whole text first (`fs.read_string`, `io.read_all`), then `parse` or a `Decoder` |
| JSON5, YAML | comments and trailing commas by `ParseOptions`; no YAML in std |
| TOML, CSV, XML | `std.encoding.toml`, `csv`, `xml` |
