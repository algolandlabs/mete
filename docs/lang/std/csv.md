# std.encoding.csv {#std-csv}

`std.encoding.csv` reads and writes text of rows and fields: comma
separated by default (RFC 4180), any one-byte separator by an option. A
field is always text; turning it into a number is the program's
(`field.parse_int()`). `mete doc std.encoding.csv` lists every item.

```mete
const csv := @import("std").encoding.csv

fn main() -> ! {
	let table := try csv.Table.parse("name,city,age\nAli,Tashkent,21\nVali,Samarkand,34\n")
	print(table.headers)                        // ["name", "city", "age"]
	print(table.count())                        // 2
	print(table.get(0, "city"))                 // Tashkent
	let mut total := 0
	for age in table.column("age") else [] {
		total += age.parse_int() else 0
	}
	print(total)                                // 55
}
```

A text that comes from a file is read first (`try fs.read_string(path)`,
[std.fs](#std-fs)), or read as it comes by a
[`StreamReader`](#std-csv.stream).

## All at once {#std-csv.decode}

`csv.decode(text)` gives every record as an array of fields;
`csv.encode(records)` writes them back.

```mete
const csv := @import("std").encoding.csv

fn main() -> ! {
	let rows := try csv.decode("a,b\n1,2\n")
	print(rows)                                 // [["a", "b"], ["1", "2"]]
	print(rows[1][0])                           // 1

	let quoted := try csv.decode("\"x, y\",\"he said \"\"hi\"\"\",\"two\nlines\"\n")
	print(quoted[0])                            // ["x, y", "he said \"hi\"", "two\nlines"]

	let text := csv.encode([["a", "b c"], ["x,y", "q\"r"]])
	print(text == "a,b c\n\"x,y\",\"q\"\"r\"\n")    // true
}
```

A field in quotes may hold the separator, a line break and, written
twice, the quote itself. The writer puts quotes only where they are
needed: around a field with the separator, a quote, a line break, or a
space at its start.

## A header row {#std-csv.table}

`csv.Table.parse(text)` takes the first record as the names of the
columns.

| Call | Gives |
|---|---|
| `t.headers`, `t.rows` | the names; the rows after them, each an array of fields |
| `t.count()` | how many rows (the header is not one) |
| `t.get(row, name)` | a field; `none` when there is no such column or row |
| `t.column(name)` | every field of a column, top to bottom; `none` when there is no such column |
| `t.column_index(name)` | where a column is |
| `t.record(row)` | a row as a map from name to field; `none` when there is no such row |

```mete
const csv := @import("std").encoding.csv

fn main() -> ! {
	let t := try csv.Table.parse("name,city\nAli,Tashkent\nVali,Samarkand\n")
	print(t.record(1))                          // {"name": "Vali", "city": "Samarkand"}
	print(t.get(0, "zip"))                      // none
	print(t.get(9, "city"))                     // none
	for row in t.rows {
		print("{row[0]} lives in {row[1]}")
	}
}
```

`csv.Table.parse_with(text, options)` takes the reader's options.

## A record at a time {#std-csv.reader}

A `Reader` gives the records one by one, with options, and goes on after a
record that is wrong.

```mete
const csv := @import("std").encoding.csv

fn main() {
	let text := "# exported\nname;qty\nnut;4\nbolt;7;extra\nscrew;2\n"
	let mut r := csv.Reader.with(text, csv.ReaderOptions{delimiter: ';', comment: '#'})
	while r.more() {
		let record := r.read() else |e| {
			print("skipped: {e}")
			continue
		}
		print("line {r.record_line()}: {record}")
	}
}
```

This prints

```text
line 2: ["name", "qty"]
line 3: ["nut", "4"]
skipped: Error.FieldCount(line: 4, got: 3, want: 2)
line 5: ["screw", "2"]
```

`more` passes over empty lines and comments, so a loop never sees an empty
record. `record_line` is the line where the record just read began.
`read_all` gives what is left as an array, and `read_into(record)` reads
into an array of yours, which a loop over a large text uses again and
again.

| `ReaderOptions` | Default | Does |
|---|---|---|
| `delimiter` | `','` | the byte between fields: `';'`, `'\t'` |
| `quote` | `'"'` | the byte around a quoted field |
| `comment` | 0: none | a line that starts with this byte is passed over |
| `trim_leading_space` | `false` | drops spaces and tabs before a field |
| `lazy_quotes` | `false` | takes a quote inside a plain field, and a lone one inside a quoted field, as text |
| `fields` | 0 | how many fields a record has: 0 as many as the first record, a number exactly that many, -1 any number |

## From a file as it comes {#std-csv.stream}

A `StreamReader` reads from anything that is an `io.BufRead`
([std.io](#std-io.buffered)), a piece at a time: a file larger than the
memory is read this way. It has `more`, `read`, `read_into` and
`record_line`, as a `Reader`.

```mete
const std := @import("std")
const csv := std.encoding.csv
const io := std.io

fn main() -> ! {
	let source := io.Buffer.from_str("a,b\n1,2\n")
	let mut s := csv.StreamReader.new(io.buf_reader(source))
	let mut record: [..]str
	let mut count := 0
	while s.more() {
		try s.read_into(record)
		count += len(record)
	}
	print(count)                                // 4
}
```

For a file, `io.buf_reader(try fs.open(path))` is the source.

## Writing {#std-csv.write}

```mete
const csv := @import("std").encoding.csv

fn main() {
	let mut w := csv.Writer.with(csv.WriterOptions{delimiter: ';', style: csv.QuoteStyle.Always})
	w.write(["name", "qty"])
	w.write(["nut; bolt", "4"])
	print(w.done() == "\"name\";\"qty\"\n\"nut; bolt\";\"4\"\n")    // true
}
```

| `WriterOptions` | Default | Does |
|---|---|---|
| `delimiter` | `','` | the byte between fields |
| `quote` | `'"'` | the byte around a quoted field |
| `crlf` | `false` | ends a record with `\r\n` and not `\n` (what a spreadsheet on Windows writes) |
| `style` | `QuoteStyle.Necessary` | `Necessary`: quotes where needed; `Always`: every field; `NonNumeric`: every field that is not a number, and the empty ones |

`w.write(record)` adds a record, `w.write_all(records)` many, and
`w.done()` gives the text and uses the writer up. A number is written by
making it text: `w.write([name, "{qty}"])`.

## Errors {#std-csv.errors}

| Error | The text | Then |
|---|---|---|
| `FieldCount(line, got, want)` | has a record with another number of fields than the first (or than `fields`) | the reader is past the record: reading goes on |
| `BareQuote(line, col)` | has a quote inside a field that does not start with one: `ab"c` | goes on; `lazy_quotes` takes it as text |
| `ExtraQuote(line, col)` | goes on after a closing quote: `"ab"c` | goes on; `lazy_quotes` takes it as text |
| `UnterminatedQuote(line)` | opens a quote at `line` and never closes it | the reader is at the end |
| `NoHeader` | is empty, and a `Table` was asked for | |
| `Io(err)` | a `StreamReader`'s source failed | the reader has stopped |
| `InvalidUtf8(line)` | a `StreamReader`'s input is not UTF-8 | the reader has stopped |

Lines count from 1, and a quoted field with line breaks in it counts
them; `col` counts bytes from 1.

## Edge cases {#std-csv.edges}

| Case | What happens |
|---|---|
| an empty text | no records: `[]`; a `Table` of it is `Error.NoHeader` |
| empty lines | passed over, wherever they are |
| no line break after the last record | the record is read all the same |
| `\r\n` line ends | read as `\n` ones; written only with `crlf` |
| `a,,c` and a line that is `,` | empty fields: `["a", "", "c"]`, `["", ""]` |
| spaces around a field | part of the field: `" a "`; `trim_leading_space` drops those before it |
| a byte order mark at the start | passed over |
| a row shorter or longer than the first | `Error.FieldCount`; with `fields: -1` every row is taken as it is |
| a short row in a `Table` read with `fields: -1` | `get` gives `none` for the field it lacks, `column` gives `""` |
| two columns with one name | `get` and `column` take the first |
| a field with a line break, written | in quotes, the break kept |
| a number, a date in a field | text: `parse_int`, `parse_float` |

```mete
const csv := @import("std").encoding.csv

fn main() -> ! {
	print(try csv.decode(""))                   // []
	print(try csv.decode("\n\na,b\n\n"))        // [["a", "b"]]
	print(try csv.decode("a,b\r\n1,2"))         // [["a", "b"], ["1", "2"]]
	print(try csv.decode("a,,c\n"))             // [["a", "", "c"]]
	print(try csv.decode(" a , b \n"))          // [[" a ", " b "]]
	print(csv.decode("a,b\n1\n"))               // Error.FieldCount(line: 2, got: 1, want: 2)
	print(csv.decode("ab\"c,d\n"))              // Error.BareQuote(line: 1, col: 3)
	print(csv.decode("\"abc\n"))                // Error.UnterminatedQuote(line: 1)
	print(csv.Table.parse(""))                  // Error.NoHeader
	let mut ragged := csv.Reader.with("a,b\n1\n", csv.ReaderOptions{fields: -1})
	print(try ragged.read_all())                // [["a", "b"], ["1"]]
}
```

## Not here {#std-csv.not}

| Looked for | Is |
|---|---|
| `csv.reader(f)`, `csv::Reader::from_path` | `csv.decode(try fs.read_string(path))`, or a `StreamReader` over `io.buf_reader(try fs.open(path))` |
| `DictReader`, rows as records | `csv.Table.parse(text)` and `t.record(i)` |
| a row into a struct | by hand, a field at a time: `Item{name: row[0], qty: row[1].parse_int() else 0}` |
| numbers and dates read as such | every field is text |
| tab separated text | `csv.ReaderOptions{delimiter: '\t'}` |
| a separator of several characters | one byte only: `text.split("\|\|")` for the rest |
| a column added, a table written back | change `t.rows` and `t.headers`, then `csv.encode` of the header and the rows |
| the encoding of a file (Latin-1, UTF-16) | UTF-8 only |
| an Excel file (`.xlsx`) | not CSV, and not in std |
