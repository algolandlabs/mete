# std.font {#std-font}

`std.font` reads TrueType and OpenType fonts: which glyph a letter has,
how wide a text is, what the outlines are. `mete doc std.font` lists every
item.

```mete
const font := @import("std").font

fn main() {
	let f := font.regular()
	print(f.family)                             // Noto Sans
	print("{font.measure(f, "Salom", 12.0):.1}")        // 34.9
	print(f.glyph('ў' as i64) != none)          // true
}
```

`font.regular()` and `font.bold()` are Noto Sans, built in: a program
draws text with no font installed. `font.open_file(path)` opens another
(`index` for one of a `.ttc`), `font.parse(bytes)` one in memory.

| You want | Call |
|---|---|
| the width of a text | `font.measure(f, text, size)` |
| glyphs with their places: kerning, ligatures, Arabic, Indic scripts | `font.shape_run`: [shaping](#std-font-shaping) |
| an outline as a path | `font.outline(f, glyph)` |
| a face for a letter that this font lacks | `font.system.faces_for(c)` |
| a variable font at a weight | `font.axes(f)`, `font.instance` |
| only the letters used, for a file | `font.subset` |

Numbers of a font (`advance`, `ascender`) are in its own units: times the
size, by `units_per_em`.

A file that is no font, or is damaged, is a `font.FontError`;
`font.describe(e)` says it. A letter the font has not is not an error:
`f.glyph(c)` is `none`, and a text shows glyph 0, an empty box.
