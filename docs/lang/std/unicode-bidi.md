# std.unicode.bidi {#std-unicode-bidi}

`std.unicode.bidi` is the Unicode bidirectional algorithm (UAX #9,
Unicode 17): the order in which a text that mixes left-to-right and
right-to-left scripts (Latin with Arabic or Hebrew) is shown. A text is
stored in the order it is read; the algorithm gives every character an
embedding level (even: left to right, odd: right to left) and a line its
order from the left.

| Function | What it gives |
|---|---|
| `bidi.levels(text, direction = Direction.Auto)` | a paragraph's `Levels`: its `base` level, each character's level, which characters the algorithm removes (embedding marks), their classes |
| `l.line(from, to)` | the levels of characters `from .. to` as a line: trailing spaces back at the paragraph's level (rule L1) |
| `l.order(from, to)` | the indexes of that line's characters from the left (rule L2) |
| `bidi.visual_order(levels)` | rule L2 over any levels: positions from the left |
| `bidi.class(c)` | a character's `Class` (`L`, `R`, `AL`, `EN`, …) |
| `bidi.mirror(c)` | the character drawn in its place in right-to-left text: `(` as `)` |
| `bidi.levels_of_classes(classes, direction)` | the same from classes alone (no bracket pairs) |

`Direction.Auto` takes the paragraph's direction from its first strong
character (rules P2, P3); `Ltr` and `Rtl` give it.

## Example {#std-unicode-bidi.example}

```mete
const bidi := @import("std").unicode.bidi

fn main() {
	// "ab אב 12": stored as read; the Hebrew word is shown right to
	// left, and the number after it stays with it (on its left).
	let text := ['a', 'b', ' ', 'א', 'ב', ' ', '1', '2']
	let l := bidi.levels(text[..])
	print(l.base)                        // 0
	print(l.levels)                      // [0, 0, 0, 1, 1, 1, 2, 2]
	print(l.order(0, len(text)))         // [0, 1, 2, 6, 7, 5, 4, 3]
}
```

## Conformance {#std-unicode-bidi.conformance}

All of Unicode's own tests pass: the 91 707 cases of
BidiCharacterTest.txt and the 770 241 of BidiTest.txt (17.0.0). The
tables come from the Unicode Character Database.

A host breaks the paragraph into lines first, then asks each line's
order: the levels are the paragraph's, the order a line's. A character
at an odd level is drawn mirrored (`mirror`).
