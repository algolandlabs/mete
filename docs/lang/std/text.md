# std.text {#std-text}

`std.text` is text made for people to read: sizes and counts in short,
lines wrapped to a width, "did you mean", a diff of two texts, HTML
escaping, names between `snake_case` and `camelCase`, a table of aligned
columns. What a `str` does by itself (`split`, `trim`, `find`, `replace`)
is in [strings](#str.methods); patterns are [std.regex](#std-regex).
`mete doc std.text` lists every item.

```mete
const std := @import("std")
const text := std.text

fn main() {
	print(text.size(1536))                      // 1.5 KiB
	print(text.plural(3, "file", "files"))      // 3 files
	print(text.duration(std.time.Duration.secs(192)))    // 3m 12s
	print(text.closest("buid", ["build", "run", "test"]))    // build
	print(text.snake("parseHTTPResponse"))      // parse_http_response
	print(text.wrap("the quick brown fox jumps over the lazy dog", 12))
	// ["the quick", "brown fox", "jumps over", "the lazy dog"]
}
```

## Numbers for people {#std-text.numbers}

| Call | Gives |
|---|---|
| `text.size(bytes)` | `1.5 KiB`, `1.0 MiB`: by 1024, one decimal; below 1024 the bytes (`1023 B`) |
| `text.size_si(bytes)` | `1.5 kB`, `1.0 MB`: by 1000 |
| `text.parse_size(text)` | the bytes of `10`, `1.5 MiB`, `2GB`, `512k`; `none` when it is not a size |
| `text.count(n)` | `999`, `1.5k`, `2.3M`, then `B` and `T` |
| `text.thousands(n)` | `1,234,567`; `sep: " "` for another separator |
| `text.ordinal(n)` | `1st`, `2nd`, `3rd`, `11th`, `22nd` |
| `text.plural(n, one, many)` | `1 file`, `0 files`, `5 files`: the number and the right word |
| `text.duration(d)` | `3m 12s`, `1h 5m`, `1d 1h`, `850ms`, `1.5s`: the two largest units |

```mete
const std := @import("std")
const text := std.text
const Duration := std.time.Duration

fn main() {
	print(text.size(1048576))                   // 1.0 MiB
	print(text.size_si(1500))                   // 1.5 kB
	print(text.parse_size("1.5 MiB"))           // 1572864
	print(text.parse_size("2MB"))               // 2000000
	print(text.parse_size("512k"))              // 524288
	print(text.parse_size("soon"))              // none
	print(text.count(2300000))                  // 2.3M
	print(text.thousands(-1234, sep: " "))      // -1 234
	print(text.duration(Duration.millis(1500))) // 1.5s
	print(text.duration(Duration.secs(90061)))  // 1d 1h
	print(text.duration(Duration.zero()))       // 0s
}
```

In `parse_size` a unit with an `i` is by 1024 (`KiB`), `kB` and `MB` are
by 1000, and a bare letter (`k`, `M`, `G`) is by 1024, as the GNU tools
read it; upper and lower case are the same. The words are English: these
calls are for logs and tools, not for a translated interface.

`text.duration` rounds for the eye. The exact text of a `Duration`, the
one that can be read back, is its own format: `"{d}"` gives `3m12s`.

## Fitting a width {#std-text.fit}

Widths are terminal columns, not bytes and not characters: a CJK
character and most emoji take two, a combining mark none.

| Call | Gives |
|---|---|
| `text.width(s)` | the columns `s` takes |
| `text.wrap(s, width)` | `s` as lines of at most `width` columns, broken between words |
| `text.fill(s, width)` | the same as one text with line breaks |
| `text.truncate(s, width)` | `s` cut to `width` columns, ending in `…` when cut; `tail: "..."` for another ending |
| `text.align(s, width, how)` | `s` padded to `width`: `text.Align.Left`, `Right`, `Center` |
| `text.indent(s, prefix)` | `prefix` before every line that is not empty |
| `text.dedent(s)` | the indentation all lines share, taken away |

```mete
const text := @import("std").text

fn main() {
	print(text.width("日本"))                    // 4
	print(text.width("é"))                      // 1
	print(text.wrap("one\n\ntwo words", 20))    // ["one", "", "two words"]
	print(text.wrap("a verylongword b", 8))     // ["a", "verylong", "word b"]
	print("[{text.truncate("hello world", 8)}]")                  // [hello w…]
	print("[{text.truncate("hello world", 8, tail: "...")}]")     // [hello...]
	print("[{text.truncate("hello", 8)}]")                        // [hello]
	print("[{text.align("ab", 6, text.Align.Right)}]")            // [    ab]
	print("[{text.align("ab", 6, text.Align.Center)}]")           // [  ab  ]
	print("[{text.align("日本", 6, text.Align.Right)}]")            // [  日本]
}
```

`wrap` keeps the text's own line breaks, makes the spaces between words
one, and cuts a word wider than the width. `"{n:10}"` and
`s.pad_start(10, " ")` count characters; for text that may hold wide
characters, `text.align` is the one that lines up on a screen.

## Did you mean {#std-text.likeness}

| Call | Gives |
|---|---|
| `text.closest(word, candidates)` | the candidate a mistyped word most likely means, or `none` |
| `text.edit_distance(a, b)` | how many characters to add, take away or change to make `a` into `b` |
| `text.typo_distance(a, b)` | the same, two neighbours swapped counted once |
| `text.similarity(a, b)` | 0.0 (nothing alike) to 1.0 (the same) |
| `text.fuzzy(pattern, s)` | whether the characters of `pattern` are in `s` in order, as an editor's picker asks; a score and the places |
| `text.fuzzy_filter(pattern, items)` | the items that match, the best first |

```mete
const text := @import("std").text

fn main() {
	let commands := ["build", "run", "test"]
	print(text.closest("buid", commands))       // build
	print(text.closest("BUILD", commands))      // build
	print(text.closest("deploy", commands))     // none
	print(text.edit_distance("kitten", "sitting"))    // 3
	print(text.edit_distance("teh", "the"))     // 2
	print(text.typo_distance("teh", "the"))     // 1
	print(text.fuzzy_filter("mn", ["main.mete", "readme.md", "mini", "none"]))    // ["mini", "main.mete"]
	print(text.fuzzy("xyz", "foo_bar") == none) // true
}
```

`closest` gives a word only when it is near: at most a third of the
word's length in typos, and always at least one. Case is not told apart.
In `fuzzy` a pattern in small letters matches either case; one with a
capital matches exactly. A `FuzzyMatch` has `score` (higher is better,
comparable only for one pattern) and `positions`, the byte offset of each
matched character.

## Changes between two texts {#std-text.diff}

```mete
const text := @import("std").text

fn main() {
	print(text.unified("a\nb\nc\n", "a\nx\nc\n", from: "old.txt", to: "new.txt"))
}
```

```text
--- old.txt
+++ new.txt
@@ -1,3 +1,3 @@
 a
-b
+x
 c
```

| Call | Gives |
|---|---|
| `text.unified(a, b)` | the text `diff -u` writes; `from:` and `to:` name the files, `context:` is the unchanged lines around a change (3) |
| `text.diff_lines(a, b)` | the lines as a list of `text.Edit` |
| `text.diff_chars(a, b)` | the same by characters, neighbours of one kind joined |
| `text.diff(a, b)` | the same for two lists of any pieces (words, tokens) |

A `text.Edit` has `op` (`text.Op.Equal`, `Delete`, `Insert`) and `text`.
Two texts that are the same give an empty `unified` text and a list of
`Equal` only.

```mete
const text := @import("std").text

fn main() {
	for edit in text.diff_chars("cat", "cart") {
		let mark := match edit.op {
			Equal => " "
			Delete => "-"
			Insert => "+"
		}
		print("{mark}{edit.text}")
	}
	print(text.unified("same\n", "same\n") == "")    // true
}
```

The loop prints ` ca`, `+r`, ` t`.

## Escaping and quoting {#std-text.escape}

| Call | Gives |
|---|---|
| `text.escape_html(s)` | `s` safe inside an element and inside a quoted attribute: `&`, `<`, `>`, `"`, `'` as entities |
| `text.unescape_html(s)` | the entities replaced: the named ones of HTML and `&#65;`, `&#x41;` |
| `text.quote(s)` | `s` as a string literal in double quotes, with its escapes |
| `text.unquote(s)` | the text of such a literal; `none` when `s` is not one |
| `text.slug(s)` | `s` for a URL or a file name: `hello-world` |

```mete
const text := @import("std").text

fn main() {
	print(text.escape_html("<b>Tom & 'Jerry'</b>"))     // &lt;b&gt;Tom &amp; &#39;Jerry&#39;&lt;/b&gt;
	print(text.unescape_html("&lt;b&gt; &amp; &copy;")) // <b> & ©
	print(text.unescape_html("&bogus; stays"))          // &bogus; stays
	print(text.quote("say \"hi\"\n"))                   // "say \"hi\"\n"
	print(text.unquote("\"a b\""))                      // a b
	print(text.unquote("no quotes"))                    // none
	print(text.slug("Hello, World! 2026"))              // hello-world-2026
}
```

`escape_html` is for text between tags and for attribute values in
quotes. It is not enough inside `<script>` or `<style>`, in a URL (that
is `std.http.url`), or in an attribute written without quotes. `slug`
keeps letters and digits of every script and does not transliterate.

## Names {#std-text.names}

`text.words` cuts a name into its words wherever it is written, and the
rest put them back in a form:

| Call | `"parseHTTPResponse"` gives |
|---|---|
| `text.words(s)` | `["parse", "HTTP", "Response"]` |
| `text.snake(s)` | `parse_http_response` |
| `text.kebab(s)` | `parse-http-response` |
| `text.constant(s)` | `PARSE_HTTP_RESPONSE` |
| `text.camel(s)` | `parseHttpResponse` |
| `text.pascal(s)` | `ParseHttpResponse` |

`text.title(s)` starts every word with a capital (`The Quick Brown Fox`)
and `text.capitalize(s)` the first one only, leaving the rest as it is.

```mete
const text := @import("std").text

fn main() {
	print(text.words("max_size-limit now"))     // ["max", "size", "limit", "now"]
	print(text.camel("max_size_limit"))         // maxSizeLimit
	print(text.pascal("max-size"))              // MaxSize
	print(text.constant("maxSize"))             // MAX_SIZE
	print(text.kebab("XMLHttpRequest"))         // xml-http-request
	print(text.title("the quick brown fox"))    // The Quick Brown Fox
	print(text.capitalize("hello World"))       // Hello World
}
```

## A table {#std-text.table}

```mete
const text := @import("std").text

fn main() {
	let mut t := text.Table.new(["name", "qty", "price"])
	t.align(1, text.Align.Right)
	t.align(2, text.Align.Right)
	t.add(["nut", "4", "0.50"])
	t.add(["long bolt", "12", "10.25"])
	print(t.render())
}
```

```text
name       qty  price
─────────  ───  ─────
nut          4   0.50
long bolt   12  10.25
```

`t.markdown()` gives the same rows as a Markdown table, the alignment in
its second line. A cell is text: format numbers before adding them. A row
with fewer cells than columns is filled with empty ones. Columns are as
wide as their widest cell, counted in terminal columns. A table drawn
with borders and colours in a terminal is `std.tui`'s.

## Edge cases {#std-text.edges}

| Case | What happens |
|---|---|
| `text.wrap(s, 0)`, a width below 1 | panic: `text.wrap: a width of 0` |
| `text.wrap("", 8)` | `[""]`: one empty line |
| a word wider than the width | cut at the width |
| `text.truncate(s, 0)` | `""` |
| a tab in `text.width` | no columns: its width depends on where it stands; replace tabs first |
| terminal colour codes in `text.width` | counted as the characters they are written with; measure the text before colouring it |
| `text.size` of a negative number | `-2.0 KiB` |
| `text.parse_size("1.5")` | `2`: bytes are whole, rounded |
| `text.parse_size("-1")`, `""` | `none` |
| `text.plural(0, "file", "files")` | `0 files`; the rule is English's: `one` only for 1 and -1 |
| `text.ordinal(11)`, `12`, `13`, `113` | `11th`, `12th`, `13th`, `113th` |
| `text.closest(word, [])` | `none` |
| `text.fuzzy("", s)` | a match of score 0 |
| `text.unquote("'a'")` | `none`: double quotes only |
| `text.unescape_html` of a name HTML has not | left as it is written |
| `text.snake("")`, `text.words("  ")` | `""`, `[]` |

## Not here {#std-text.not}

| Looked for | Is |
|---|---|
| `textwrap.wrap`, `textwrap.dedent`, `textwrap.shorten` | `text.wrap`, `text.dedent`, `text.truncate` |
| `humanize.naturalsize`, `humansize`, `bytesize` | `text.size`, `text.size_si`, `text.parse_size` |
| `difflib.unified_diff`, `diff -u` | `text.unified(a, b)` |
| `difflib.get_close_matches`, Levenshtein | `text.closest`, `text.edit_distance` |
| `html.escape`, `html.unescape` | `text.escape_html`, `text.unescape_html` |
| `repr(s)`, `%q`, `{:?}` of a string | `text.quote(s)` |
| `s.title()`, `s.capitalize()`, `heck`, `inflection` | `text.title`, `text.capitalize`, `text.snake` and the rest |
| `s.upper()`, `s.lower()`, `s.trim()`, `s.split()`, `s.replace()` | methods of `str`: [strings](#str.methods) |
| padding by characters: `ljust`, `rjust`, `{:>10}` | `s.pad_end(10, " ")`, `s.pad_start(10, " ")`; by terminal columns `text.align` |
| the plural of a word by itself (`pluralize("box")`) | not in std: give both forms to `text.plural` |
| sizes, counts and plurals in other languages | not in std: the words here are English |
| a URL's escaping, `%20` | `std.http.url` |
| a pattern, a regular expression | [std.regex](#std-regex) |
| whether a character is a letter, its case, its width | `std.unicode` |
| colours and styles in a terminal | `std.term` |
| a table with borders, scrolling, colours | `std.tui` |
