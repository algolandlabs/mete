# Mete's brand

The logo, the colours, and how they are used. Open `index.html` in a
browser to see all of it, in dark and light.

## Files

| Path | What it is |
|------|------------|
| `index.html` | everything on one page; it uses the files below |
| `logo/mark-on-light.svg` | the logo, dark, for a light background |
| `logo/mark-on-dark.svg` | the logo, light, for a dark background |
| `logo/mark-blue.svg` | the logo in blue |
| `colors/colors.toml` | every colour: the source |
| `colors/colors.css` | the same colours as CSS variables (`--mete-...`) |

`colors.toml` is changed first, then `colors.css` to match it.

## The logo

The Old Turkic (Orkhon) letter **em**, 𐰢 (U+10C22): the M of Mete, from
the alphabet of the Kül Tigin inscriptions. It is drawn as the letter is
written, on a 45° grid:

- two strokes: a chevron, and an X that stops on it at 90°;
- every edge at 45°;
- the chevron's ends run 28 past the diamond (the diamond's half is 40);
- the X's left arms are 50 long, cut upright at their ends;
- the stroke is 22.

Rules:

- One colour: dark on a light background, light on a dark one, or blue.
- Not redrawn, stretched, turned, outlined or given effects.
- Not smaller than 16 px.

## The name

`mete`, in lower case.

## Colours

- **Dark mode is the default**; light mode follows the system's setting.
- **Blue is the one accent**: links, buttons, focus, highlights.
- **Red, yellow and green** mean error, warning and success, and nothing
  else.
- **Gold** is for print only (book cover, poster, stickers), never on a
  screen.
- Every text colour reads on its background at a WCAG contrast of at
  least 4.5.

## In the terminal

- The 16 ANSI colours, so the user's own theme picks the shades; the
  exact values in `colors.toml` apply only when the background is known.
- Blue is the only accent; plain text keeps the terminal's colour; no
  background colours.
- No colour with `NO_COLOR`, or when the output is not a terminal.

`mete` follows these. Bare `mete` on a terminal shows the logo in block characters (computed
from its construction); the letter 𐰢 itself
appears nowhere else, as not every terminal font has it. `index.html`
shows what `mete` prints.

## Not decided yet

- The typeface of the name. `index.html` shows Futura only as a stand-in.
- A heavier cut of the logo for 24 px and smaller.
