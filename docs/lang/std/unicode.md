# std.unicode {#std-unicode}

`std.unicode` is what characters are: classes, case, width on a screen,
boundaries, encodings. `mete doc std.unicode` lists every item.

```mete
const unicode := @import("std").unicode

fn main() {
	print(unicode.is_letter('ў'))               // true
	print(unicode.upper("straße"))              // STRASSE
	print(unicode.fold_equal("STRASSE", "straße"))      // true
	print(unicode.display_width_str("日本"))    // 4
	print(len(unicode.seg.graphemes("e\u{301}x")))      // 2
}
```

| You want | Take |
|---|---|
| to know what a character is | `is_letter`, `is_digit`, `is_space`, `is_punct`, `is_upper`, `is_emoji`, `category(c)`, `script(c)` |
| the same for ASCII only | `is_ascii_digit`, `is_ascii_alpha` |
| capital and small letters | `upper(s)`, `lower(s)`, `title(s)`; `upper_in(s, Locale.Turkish)` for `i` → `İ` |
| to compare without case | `fold_equal(a, b)`, or `fold(s)` as a key |
| bytes to text | `utf8.from_bytes(b)` (an error for bytes that are not UTF-8), `utf8.from_bytes_lossy(b)` |
| UTF-16 | `utf16.encode(s)` and back |
| characters as people see them, words, lines | [`unicode.seg`](#std-unicode-seg) |
| text that runs from right to left | [`unicode.bidi`](#std-unicode-bidi) |
| a domain name as ASCII | `punycode.to_ascii(name)` |

## Words {#std-unicode.words}

`seg.words` cuts a text where Unicode does (UAX #29) and gives the spaces and
the punctuation too; `is_word_like` keeps letters and numbers.

```mete
const std := @import("std")
const seg := std.unicode.seg

fn main() {
	let mut count: map[str]i64
	for w in seg.words("Don’t: o‘zbek, O‘ZBEK, well-known 12") {
		if seg.is_word_like(w) {
			let key := w.lower()
			count[key] = (count.get(key) else 0) + 1
		}
	}
	print(count)            // {"don’t": 1, "o‘zbek": 2, "well": 1, "known": 1, "12": 1}
}
```

## Edge cases {#std-unicode.edges}

| Case | What happens |
|---|---|
| `len(s)` | bytes; `s.char_count()` counts code points, `seg.graphemes` what a person counts |
| `upper` may be longer | `ß` → `SS` |
| `is_digit('٣')` | true: digits of every script; `digit_value` gives 3 |
| Uzbek `ʻ` and `'` | two characters: decide on one and `replace` the other |
| the same letter written in two ways (`é`, `e` and an accent) | not equal; normal forms (NFC, NFD) are not in std |
