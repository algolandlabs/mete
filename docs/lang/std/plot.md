# std.plot {#std-plot}

`std.plot` draws charts: lines, points, bars, histograms, heat maps,
functions, fields. `mete doc std.plot` lists every item.

```mete
const plot := @import("std").plot

fn main() {
	let p := plot.Plot{
		title: "Harorat",
		x: plot.Axis{title: "yil"},
		y: plot.Axis{title: "°C"},
		layers: [
			plot.line([2023.0, 2024.0, 2025.0], [14.3, 15.0, 15.2], label: "Toshkent"),
			plot.points([2023.0, 2024.0, 2025.0], [13.1, 13.4, 13.9], label: "Urganch"),
		],
	}
	print(p.svg(320.0, 200.0).starts_with("<svg"))      // true
	print(p.problems())                         // []
}
```

A `Plot` is a value: layers over one another, axes, a title. Then:

| You want | Call |
|---|---|
| a file | `fs.write_string("a.svg", p.svg(480.0, 300.0))`, `image.write_file("a.png", p.png(480.0, 300.0, 2.0))` |
| it in a PDF or a window | `p.scene(w, h)` |
| several beside one another | `plot.Grid{plots: [a, b], cols: 2}` |

| Layer | From |
|---|---|
| `line`, `step`, `area`, `points`, `bubble`, `stem` | x and y |
| `bar`, `hbar`, `pie` | names and values |
| `hist`, `density`, `boxplot`, `violin` | the values themselves |
| `errorbars`, `band`, `trend` | x, y and how sure |
| `heatmap`, `colormesh`, `contour` | a grid or a function of two variables |
| `function`, `parametric`, `quiver`, `riemann` | functions |
| `rule`, `vrule`, `text` | a mark |

## Edge cases {#std-plot.edges}

| Case | What happens |
|---|---|
| x and y of different lengths, nothing to show on a logarithmic axis | drawn as far as it goes; `problems()` says it in words: print it |
| `[1, 2, 3]` | does not compile: values are `f64`, `[1.0, 2.0, 3.0]` |
| dates on x | numbers, as `date.year()`; there is no axis of dates |
| the ends of an axis | from the data; `Axis{min: 0.0}` fixes one |
