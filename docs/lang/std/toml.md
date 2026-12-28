# std.encoding.toml {#std-toml}

`std.encoding.toml` reads and writes TOML 1.0, the format of settings
files (`mete.toml` is one). A text becomes a struct of yours in one call
(`toml.decode`), or a tree to look into (`toml.parse` gives a
`toml.Value`); a value of yours becomes a text by `toml.stringify`.
`mete doc std.encoding.toml` lists every item.

```mete
const toml := @import("std").encoding.toml

struct Server {
	host: str
	port: u16
	tags: [..]str
	note: ?str
}

struct Config {
	title: str
	debug: bool
	server: Server
}

fn main() -> ! {
	let text := "title = \"demo\"\ndebug = true\n\n[server]\nhost = \"localhost\"\nport = 8080\ntags = [\"a\", \"b\"]\n"
	let config := try toml.decode[Config](text)
	print(config.title)                         // demo
	print(config.server.port)                   // 8080
	print(config.server.tags)                   // ["a", "b"]
	print(config.server.note)                   // none
}
```

The text of that program is this file:

```toml
title = "demo"
debug = true

[server]
host = "localhost"
port = 8080
tags = ["a", "b"]
```

A settings file is read first: `try fs.read_string("app.toml")`
([std.fs](#std-fs)).

## Into a type {#std-toml.decode}

`toml.decode[T](text)` gives a `T` or an error. What a type takes:

| The type | Takes |
|---|---|
| `i8` … `i64`, `u8` … `u64` | an integer in the type's range |
| `f32`, `f64` | a float, an integer too |
| `bool`, `str` | `true` / `false`; a string |
| `char` | a string of one character |
| an enum without fields | a string that is a variant's name |
| `[..]T`, `[N]T` | an array; an array of tables (`[[users]]`) for a `T` that is a struct |
| `map[str]V` | a table |
| a struct | a table: each field from the key of its name |
| `?T` | what `T` takes; `none` when the key is absent |
| `time.Time`, `time.DateTime`, `time.Date`, `time.TimeOfDay` | a date-time with an offset, without one, a date, a time ([std.time](#std-time)) |
| `toml.Value` | anything, kept as the tree |

A field that is not optional and has no key is an error; a key that no
field has is passed over. TOML has no null, so an optional field is
`none` by its key not being there.

```mete
const std := @import("std")
const toml := std.encoding.toml
const time := std.time

enum Level {
	Debug
	Info
}

struct User {
	name: str
}

struct Settings {
	level: Level
	ratio: f64
	day: time.Date
	limits: map[str]i64
	users: [..]User
}

fn main() -> ! {
	let s := try toml.decode[Settings]("level = \"Info\"\nratio = 2\nday = 2026-01-02\n\n[limits]\nmb = 5\n\n[[users]]\nname = \"ali\"\n\n[[users]]\nname = \"vali\"\n")
	print(s.level)                              // Level.Info
	print(s.ratio)                              // 2.0
	print(s.day)                                // 2026-01-02
	print(s.limits)                             // {"mb": 5}
	print(s.users[1].name)                      // vali

	print(toml.decode[User]("name = 7\n"))
	// DecodeError.Mismatch(path: "name", expected: "str", found: "integer")
	print(toml.decode[User]("nick = \"a\"\n"))
	// DecodeError.Missing(path: "name")
	print(toml.decode[Settings]("level = \"Loud\"\n"))
	// DecodeError.Mismatch(path: "level", expected: "Level", found: "\"Loud\"")
}
```

`decode` fails with a `toml.Error` when the text is not TOML
([below](#std-toml.errors)) and with a `toml.DecodeError` when it is and
does not fit the type; the `path` is the keys and indexes that lead to the
place: `server.port`, `users[1].name`. `toml.from_value[T](v)` does the
same from a `Value`, a part of a document for one.

## Into a tree {#std-toml.parse}

```mete
const toml := @import("std").encoding.toml

fn main() -> ! {
	let doc := try toml.parse("title = \"demo\"\n\n[server]\nhost = \"localhost\"\nport = 8080\nratio = 0.5\n\n[[user]]\nname = \"ali\"\n\n[[user]]\nname = \"vali\"\n")
	print(doc.get_str("title"))                 // demo
	print(doc.keys())                           // ["title", "server", "user"]

	let port := doc.path("server.port") else toml.Value.Int(0)
	print(port.as_i64())                        // 8080
	print(doc.path("server.color") == none)     // true

	let server := doc.get("server") else toml.Value.Table({})
	print(server.get_i64("port"))               // 8080
	print(server.get_f64("ratio"))              // 0.5
	print(server.get_str("port"))               // none

	let users := doc.get("user") else toml.Value.Array([])
	for u in users.as_array() else [] {
		print(u.get_str("name"))
	}
	if let fields := server.as_table() {
		for key, value in fields {
			print("{key}: {value.kind()}")
		}
	}
}
```

A `Value` is one of `Str`, `Int`, `Float`, `Bool`, `OffsetDateTime`,
`LocalDateTime`, `LocalDate`, `LocalTime`, `Array` and `Table`;
`v.kind()` names it ("string", "integer", "float", "bool",
"offset-datetime", "local-datetime", "local-date", "local-time", "array",
"table"). The whole document is a `Table`.

| Call | Gives |
|---|---|
| `v.get_str(key)`, `get_i64`, `get_f64`, `get_bool` | the key of a table as that type; `none` when it is absent or of another kind |
| `v.get(key)`, `v.at(i)` | a copy of a key's value or an array's item; `none` when there is none |
| `v.path("a.b.c")` | the value down a path of tables; `none` when it leads nowhere |
| `v.as_str()`, `as_i64`, `as_f64`, `as_bool`, `as_array`, `as_table` | the value as that type, or `none` |
| `v.is_table()`, `v.is_array()`, `v.keys()`, `v.len()` | `keys` in the order of the text |
| `v.set(key, x)` | a copy of the table with the key set |

`path` goes through tables only: an item of an array is reached by `at`
(`doc.get("user")`, then `.at(0)`). A key with a dot in it (`"a.b" = 1`)
is read by `get`, not by `path`.

## Writing {#std-toml.write}

`toml.stringify(x)` writes a struct or a map as a document: its plain keys
first, then a `[table]` for each struct or map inside, a `[[table]]` for
each item of an array of them. A field that is `none` is left out.
`toml.encode(v)` writes a `Value`.

```mete
const toml := @import("std").encoding.toml

struct Server {
	host: str
	port: i64
	note: ?str
}

struct Config {
	title: str
	server: Server
	limits: map[str]i64
}

fn main() {
	let c := Config{title: "demo", server: Server{host: "h", port: 80, note: none}, limits: {"mb": 5}}
	print(toml.stringify(c) == "title = \"demo\"\n\n[server]\nhost = \"h\"\nport = 80\n\n[limits]\nmb = 5\n")    // true
}
```

Comments and the layout of a text are not kept: a document read and
written again has the same values in the same order, laid out afresh. To
change one value of a file a person keeps, with its comments, the file is
changed as text.

## The text {#std-toml.text}

What the reader takes, in short (TOML 1.0, all of it):

| Written | Is |
|---|---|
| `key = value`, `"a key" = 1`, `a.b = 1` | a key; in quotes when it has other characters; dotted: the key `b` of the table `a` |
| `[server]`, `[a.b]` | a table: the keys below it are its |
| `[[user]]` | one more item of the array of tables `user` |
| `"text\n"`, `'C:\path'` | a string with escapes; one without (single quotes) |
| `"""…"""`, `'''…'''` | a string of many lines |
| `1_000`, `0xff`, `0o17`, `0b11`, `+5` | integers: 1000, 255, 15, 3, 5 |
| `1.5`, `1e3`, `inf`, `nan` | floats |
| `true`, `false` | booleans, in small letters only |
| `2026-01-02T03:04:05Z`, `…+05:00` | a date-time with an offset |
| `2026-01-02T03:04:05`, `2026-01-02`, `07:30:00` | a local date-time, a date, a time |
| `[1, "two", [3]]` | an array; its items may differ in kind |
| `{x = 1, y = 2}` | a table on one line |
| `# …` | a comment, to the end of the line |

## Errors {#std-toml.errors}

Every `toml.Error` carries `line` and `col`, both from 1; `col` counts
bytes.

| Error | The text |
|---|---|
| `UnexpectedEnd` | ends inside a string, an array or an inline table, or after `=` |
| `Unexpected(found, expected)` | has something that cannot be there: `a 1` (expected `=`), `b = True` |
| `BadValue(what)` | has a number, a date or a time that is none: `01`, `2026-13-01`, an integer past an `i64`; `what` says how |
| `BadEscape` | has a `\` escape that does not exist |
| `Redefined(key)` | gives a key a value twice, or writes a table twice |
| `ControlCharacter` | has a raw control character inside a string |
| `TooDeep` | nests arrays or inline tables deeper than 128 |

```mete
const toml := @import("std").encoding.toml

fn main() {
	print(toml.parse("a = 1\na = 2\n"))
	// Error.Redefined(line: 2, col: 1, key: "a")
	print(toml.parse("[t]\nx = 1\n[t]\ny = 2\n"))
	// Error.Redefined(line: 3, col: 1, key: "t")
	print(toml.parse("a = 01\n"))
	// Error.BadValue(line: 1, col: 5, what: "a number may not start with 0: `01`")
	print(toml.parse("a = "))
	// Error.UnexpectedEnd(line: 1, col: 5)
	print(toml.parse("b = True\n"))
	// Error.Unexpected(line: 1, col: 5, found: "`T`", expected: "a value")
	print(toml.valid("a = 1\n"))                // true
}
```

## Edge cases {#std-toml.edges}

| Case | What happens |
|---|---|
| an empty text, or only comments | an empty table |
| a key twice, a table header twice | `Error.Redefined`: TOML forbids it |
| `[a]` after `a.b = 1` | `Error.Redefined` |
| an integer past an `i64` (`9223372036854775808`) | `Error.BadValue`, "integer out of range" |
| a `u64` past an `i64`, written | a panic that names the number: TOML has no such integer; write it as a string |
| `1` for an `f64` field, `1.0` for an `i64` field | taken as 1.0; `DecodeError.Mismatch`, found "float" |
| a field that is `none`, written | left out |
| an optional field whose key is absent, read | `none` |
| a table inside an array inside a table (`[[a.b]]`) | read |
| `inf`, `nan` | floats, read and written as those words |
| a date that is none (`2026-13-01`) | `Error.BadValue`, "not a date" |
| comments, blank lines, the order of tables | comments and layout are gone when written back; the order of keys stays |

## Not here {#std-toml.not}

| Looked for | Is |
|---|---|
| `toml.loads`, `toml::from_str`, `tomllib.load(f)` | `toml.decode[T](text)`, or `toml.parse(text)`; a file by `fs.read_string` first |
| `doc["server"]["port"]` | `doc.path("server.port")` |
| `doc.path("user.0.name")` | `path` is tables only: `doc.get("user")`, `.at(0)`, `.get_str("name")` |
| `for k, v in doc` | `if let fields := doc.as_table() { for k, v in fields { } }` |
| a default for a missing key | an optional field and `else`: `config.server.note else "none"` |
| a key named otherwise than the field (`max-size`) | read the tree: `doc.get_i64("max-size")` |
| a file changed with its comments kept | not in std: change the text |
| `null` | no such value in TOML: leave the key out |
| YAML, INI | not in std |
| JSON | [std.encoding.json](#std-json) |
