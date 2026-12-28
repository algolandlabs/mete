# std.graphics {#std-graphics}

`std.graphics` is a `Scene`: shapes, text and pictures in the order they
are drawn, which other packages turn into SVG, pixels, a PDF or a window.
`mete doc std.graphics` lists every item.

```mete
const std := @import("std")
const graphics := std.graphics
const image := std.image

fn main() {
	let mut scene := graphics.Scene.new(100.0, 60.0)
	scene.rect(10.0, 10.0, 80.0, 40.0, graphics.Color{r: 200, g: 0, b: 0})
	scene.stroke(graphics.circle(50.0, 30.0, 12.0), graphics.Stroke{width: 2.0})
	scene.text(graphics.Text{text: "Salom", x: 14.0, y: 46.0})
	print(scene.svg().starts_with("<svg"))      // true

	let mut pixels := image.Image.new(200, 120, 4)
	image.raster.fill_scene(pixels, scene, 2.0)
	print(pixels.rgba(40, 30))                  // (200, 0, 0, 255)
}
```

The origin is the top left corner and y goes down. Lengths are in any unit
you like; the host scales them.

| You want | Call |
|---|---|
| a shape filled, a line | `fill(path, color)`, `stroke(path, Stroke{…})`, `rect`, `line` |
| a path | `graphics.rectangle`, `graphics.circle`, or `font.Path.new()` with `move_to`, `line_to`, `cubic_to`, `close` |
| text | `text(Text{…})`: `y` is the line the letters stand on |
| a picture, a gradient | `picture(pixels, x, y, w, h)`, `shade(path, gradient)` |
| a part moved, turned, cut, seen through | `group(inner, transform: Matrix.rotate(30.0), opacity: 0.5)` |
| a colour from CSS text | `graphics.parse_color("#c80000")` |

Where it goes: `scene.svg()`; `std.image.raster`; a page of
[std.pdf](#std-pdf); [std.window](#std-window).
For diagrams with nodes and arrows take [std.draw](#std-draw).
