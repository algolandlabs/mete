# std.svg {#std-svg}

`std.svg` reads an SVG picture into a `graphics.Scene`, in points with y
going down, ready for any host that draws scenes (std.pdf, std.image's
rasterizer). It reads the static part of SVG: what matplotlib, Inkscape,
draw.io and dvisvgm (LaTeX) write.

| Function | What it gives |
|---|---|
| `svg.read(text, options = Options{})` | `Error!Svg`: the picture's `width` and `height` in points, its `scene`, and `warnings` for what was left out |
| `svg.describe(e)` | the error as a message |

`Options.fonts` lists faces by family (`svg.Face{family: "Noto Serif",
bold: false, italic: false, font: f}`); a text whose families match none
is set in std.font's Noto Sans. `Options.read` reads files an `<image>`
names (a relative name joined to `Options.base`, the SVG's folder);
without it such pictures are left out, with a warning.

## Example {#std-svg.example}

```mete
const svg := @import("std").svg

fn main() {
	let pic := svg.read("<svg xmlns='http://www.w3.org/2000/svg' width='40' height='20'><rect width='40' height='20' fill='rgb(0, 128, 255)'/></svg>") else |e| {
		print(svg.describe(e))
		return
	}
	print(pic.width)                     // 30.0
	print(len(pic.warnings))             // 0
}
```

## What is read {#std-svg.subset}

- The size: `width` and `height` with units (px, pt, pc, mm, cm, in;
  a percentage takes the viewBox's), `viewBox` and
  `preserveAspectRatio`, a nested `<svg>` as a viewport of its own.
- Shapes: `path` (all commands, arcs as cubic curves), `rect` (`rx`,
  `ry`), `circle`, `ellipse`, `line`, `polyline`, `polygon`.
- Paint: colours (CSS names, `#hex`, `rgb()`, `rgba()`, `hsl()`,
  `currentColor`), `none`, `url(#…)` with a fallback; `opacity`,
  `fill-opacity`, `stroke-opacity`, `fill-rule`, stroke width, caps,
  joins, dashes. Linear and radial gradients (`gradientUnits`,
  `gradientTransform`, `href` chains, stops with opacity) and patterns,
  on fills and strokes.
- Structure: `g`, `a`, `defs`, `use` (of any element, or a `symbol`),
  `switch` (its first child that is not HTML), transforms, `clip-path`,
  `display`, `visibility`.
- Text: `text` and `tspan` with `x`, `y`, `dx`, `dy`, `text-anchor`,
  `font-family`, `font-size`, `font-weight`, `font-style`,
  `letter-spacing`; spaces collapsed as SVG does.
- CSS: `<style>` sheets (`*`, tags, `.class`, `#id` and compounds of
  them) and `style=` attributes, in CSS's cascade with `!important`.
- Pictures: `<image>` of PNG, JPEG, GIF or BMP, embedded as `data:` or
  read through `Options.read`.

Approximated, with a warning: masks (their shapes clip, their brightness
becomes opacity), one `x` or `y` per character (one per run), text on a
path (set straight). Left out, with a warning: filters (a later task),
markers, `<foreignObject>`, scripts and animation.
