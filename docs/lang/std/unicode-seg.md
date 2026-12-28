# std.unicode.seg {#std-unicode-seg}

`std.unicode.seg` splits text the way a reader sees it (UAX #29,
Unicode 17) and finds where its lines may break (UAX #14). A **grapheme cluster** is one visible character, however
many code points it takes: `e` with a combining accent, a flag (two
regional indicators), a family emoji joined by ZWJ, a Hangul syllable
written as jamo. A cursor, a delete or a column count works on clusters.
A **word** boundary is where a word move stops and what a double click
selects.

Offsets are byte offsets into the `str` (its UTF-8). Every offset the
functions give back starts a character, so slicing with two of them
never panics.

| Function | What it gives |
|---|---|
| `seg.graphemes(s)` | the clusters of `s`, each a slice of it |
| `seg.grapheme_breaks(s)` | every cluster boundary, `0` and `len(s)` included |
| `seg.next_grapheme(s, at)` / `seg.prev_grapheme(s, at)` | the boundary after / before byte `at`: a cursor's move right / left |
| `seg.is_grapheme_boundary(s, at)` | whether a cluster starts at `at` |
| `seg.GraphemeBreaker.new()`, `b.feed(c)` | the same boundaries for a text fed a character at a time, in chunks (a rope) |
| `seg.words(s)`, `seg.word_breaks(s)` | the pieces between word boundaries: words, spaces, punctuation |
| `seg.next_word(s, at)` / `seg.prev_word(s, at)` | the word boundary after / before `at` |
| `seg.is_word_like(piece)` | whether a piece has a letter, a digit or a connector such as `_` |
| `seg.line_breaks(s)` | every place a line may be broken (UAX #14): `LineBreak{at, mandatory}`, `len(s)` last |
| `seg.next_line_break(s, at)` | the first of them after byte `at` |
| `unicode.wrap_points(s, columns)` | where the lines start when `s` is wrapped to a width |
| `unicode.display_width_graphemes(s)` | columns in a terminal that draws whole clusters |
| `unicode.display_width_grapheme(g)` | columns of one cluster: 2 for a ZWJ family or a flag |

## Example {#std-unicode-seg.example}

```mete
const unicode := @import("std").unicode
const seg := unicode.seg

fn main() {
	// e + accent, the flag of Uzbekistan, a family, "!": four clusters.
	let s := "e\u{301}🇺🇿👨\u{200D}👩\u{200D}👧!"
	print(len(seg.graphemes(s)))           // 4
	print(seg.next_grapheme(s, 0))         // 3
	print(seg.prev_grapheme(s, len(s)))    // 29
	print(seg.words("can't stop, 3.14"))   // ["can't", " ", "stop", ",", " ", "3.14"]
	print(seg.is_word_like("x_1"))         // true
}
```

## Lines {#std-unicode-seg.lines}

`seg.line_breaks` finds the **break opportunities** of UAX #14: after a
space or a hyphen, between two Chinese characters, but not before a
comma, inside a number or between a quote and its word. An opportunity is
`mandatory` after a line feed, a carriage return or a line or paragraph
separator. The end of the text is always one, the start never. An empty
text has none. `seg.next_line_break` reads only the paragraph around `at`.

`unicode.wrap_points(s, columns)` chooses among them: each line ends at
its last opportunity that fits, by `display_width_str`. Spaces at the end
of a line hang past the width. A word wider than a line is cut between
grapheme clusters. The first point is always 0.

Thai, Lao, Khmer and Burmese put no spaces between words: finding their
words needs a dictionary, which this does not have, so such text breaks
only at spaces and punctuation.

```mete
const unicode := @import("std").unicode

fn main() {
	for b in unicode.seg.line_breaks("well-known fact\n3,14 %") {
		print("{b.at} {b.mandatory}")
	}
	// 5 false: after the hyphen
	// 11 false
	// 16 true: after the newline
	// 21 false
	// 22 false: the end
	let s := "the quick brown fox"
	print(unicode.wrap_points(s, 10))    // [0, 10]
}
```

## Moves cost the cluster, not the text {#std-unicode-seg.moves}

A cluster boundary depends on the two characters around it, except for
three rules that look further back: Indic conjuncts (GB9c), emoji ZWJ
sequences (GB11) and regional-indicator pairs (GB12, GB13).
`is_grapheme_boundary` checks the pair and walks back only for those,
so `next_grapheme` and `prev_grapheme` cost about one cluster.

Word rules look both ways past ignored characters (format characters,
extenders). A line break is always a word boundary on both of its
sides, so `next_word` and `prev_word` run the rules over the line
around `at` alone.

## Width in a terminal {#std-unicode-seg.width}

Terminals differ. One that measures code point by code point
(`wcwidth`) takes `unicode.display_width_str`: a family emoji is 6
columns there. One that draws whole clusters takes
`unicode.display_width_graphemes`: the family is 2. Terminals that
answer mode 2027 (kitty, WezTerm, Ghostty, foot) draw whole clusters.

## Conformance {#std-unicode-seg.conformance}

All of Unicode's own tests pass: the 766 cases of GraphemeBreakTest.txt
and the 1 944 of WordBreakTest.txt (17.0.0). Each case is also checked
from both sides (`next_*` and `prev_*`), at every offset
(`is_grapheme_boundary`) and fed a character at a time
(`GraphemeBreaker`). All 19 338
cases of LineBreakTest.txt pass too, `next_line_break` from every
offset. The tables come from the Unicode Character
Database.
