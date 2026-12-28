# std.draw {#std-draw}

`std.draw` is technical drawings by code: nodes, arrows between them,
geometry, dimensions. Its result is a [scene](#std-graphics). `mete doc
std.draw` lists every item.

```mete
const draw := @import("std").draw

fn main() {
	let mut c := draw.Canvas.new()
	let parser := c.node("Parser", draw.pt(0.0, 0.0))
	let sema := c.node("Sema", draw.pt(4.0, 0.0))
	c.connect(parser, sema, style: draw.Style{}.arrow())
	c.circle(draw.pt(2.0, -2.0), 0.5, style: draw.Style{}.dashed())
	print(c.scene().svg().starts_with("<svg"))  // true
	print(c.problems())                         // []
}
```

Points are in centimetres and y goes **up**, as in mathematics
(`Canvas.new(unit: draw.MM)` for others). `scene()` is just as large as
the drawing.

| You want | Take |
|---|---|
| boxes and arrows | `node`, `connect`, `connect_hv`, `connect_bent`; `node.right(1.0)` is a place beside one |
| lines and shapes | `line`, `polyline`, `polygon`, `rect`, `circle`, `arc`, `bezier`, `smooth`, `grid` |
| text, a label on a line, a dimension | `text`, `label`, `dimension`, `angle_mark` |
| looks | `Style{…}` or `.thick(2.0)`, `.filled(color)`, `.colored(color)`, `.arrow()`; `define(name, style)` names one |
| geometry | `polar(degrees, r)`, `mid(a, b)`, `meet(a, b, c, d)`, `circumcircle` |

Angles are in degrees, counter-clockwise. A name of a style that is not
defined and a `begin` without its `end` do not stop the drawing; they are
in `problems()`.
