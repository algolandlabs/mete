# JSON, TOML and CSV {#howto-data}

JSON and TOML read into a struct, and check it on the way; CSV gives rows
of texts.

```mete
const std := @import("std")
const json := std.encoding.json
const toml := std.encoding.toml
const csv := std.encoding.csv

struct User {
	name: str
	age: i64
	email: ?str = none
}

fn main() -> ! {
	let user := try json.decode[User]("\{\"name\": \"Ali\", \"age\": 20\}")
	print("{user.name} {user.age} {user.email}")    // Ali 20 none
	print(json.stringify(user))                 // {"name":"Ali","age":20,"email":null}

	let config := try toml.decode[User]("name = \"Vali\"\nage = 31\n")
	print(config.name)                          // Vali

	let table := try csv.Table.parse("name,age\nAli,20\nVali,31\n")
	for row in table.rows {
		print(row)                              // ["Vali", "31"]
	}
	let broken := json.decode[User]("\{\}") else |e| {
		print(e)                                // DecodeError.Missing(path: ".name")
		return
	}
	print(broken.name)
}
```

From a file: `json.decode[User](try fs.read_string(path))`. When the shape
is not known, `json.parse(text)` gives a `json.Value`.

More: [json](#std-json), [toml](#std-toml), [csv](#std-csv).
