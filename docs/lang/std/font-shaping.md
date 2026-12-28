# std.font: shaping {#std-font-shaping}

`font.shape_run` turns a run of characters into the glyphs a font draws
for it, for scripts whose letters change with their neighbours and carry
marks: Arabic (with Persian, Urdu, Uyghur…), Hebrew with its points. It
follows the font's OpenType tables, as HarfBuzz does.

| Function | What it gives |
|---|---|
| `font.shape_run(f, chars, script = "arab", rtl = true)` | the run's `Glyph`s in visual order (left to right) |

A `Glyph` has its `glyph` id, its `advance`, its offset from the pen
(`dx`, `dy`; font units, y up), the characters it stands for (`text`),
and its `cluster`: the index of the first character of the group it
belongs to (a letter with its marks; the letters of a ligature).

A run is of one script and one direction: a host splits a paragraph with
`std.unicode.bidi` (and by script), shapes each run, and sets the runs in
their visual order.

## Example {#std-font-shaping.example}

```mete
const std := @import("std")

fn main() {
	// The built-in face has Latin only: a left-to-right run, its "fi"
	// one ligature glyph that stands for both letters.
	let f := std.font.regular()
	let gs := std.font.shape_run(f, ['f', 'i', 'x'][..], script: "latn", rtl: false)
	print(len(gs))                       // 2
	print(gs[0].text)                    // fi
	print(gs[1].cluster)                 // 2
}
```

An Arabic run with a font of the document's own:

```text
let f := std.font.parse(bytes[..]) else { return }
// "سلام": four letters, joined; given from the left, so the last
// letter comes first: gs[0].cluster is 3.
let gs := std.font.shape_run(f, ['س', 'ل', 'ا', 'م'][..])
```

## What is done {#std-font-shaping.rules}

- Each letter's form (isolated, initial, medial, final) from Unicode's
  joining types; marks do not break joining; tatweel and the zero width
  joiner join, the zero width non-joiner parts.
- Marks after a base in the order fonts expect (a shadda before its
  vowel; Unicode's Arabic mark rule, UTR #53).
- The font's substitutions (GSUB: single, multiple, alternate, ligature,
  context, chaining context) in OpenType's order for Arabic: `ccmp`
  `locl`, the forms `isol` `fina` `medi` `init`, `rlig`, `rclt` `calt`,
  `liga` `clig` `mset`; lookup flags and GDEF classes.
- The font's positions (GPOS: single and pair adjustment, mark to base,
  mark to ligature, mark to mark, contexts): `kern`, `dist`, `mark`,
  `mkmk`. Marks take no width.
- Mirrored characters in a right-to-left run (`(` drawn as `)`).

Checked against HarfBuzz 15.2: 45 texts (Arabic, Persian, Urdu, Uyghur;
vowels, shadda, lam-alef, tatweel, joiners) give the same glyphs,
clusters, advances and offsets with Noto Naskh Arabic (in the tests),
Arial, Times New Roman, Tahoma, Arial Unicode and SF Arabic.

Not done yet: fonts with Apple's AAT tables only (`morx`: Geeza Pro,
Baghdad), cursive attachment (`curs`, Nastaliq), `stch`, reverse
chaining substitution, and the fallbacks for fonts without GPOS marks.
