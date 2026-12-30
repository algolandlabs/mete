# std.image {#std-image}

`std.image` reads, changes and writes pictures. `mete doc std.image` lists
every item.

```mete
const std := @import("std")
const image := std.image
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-image-")
	defer fs.remove_all(dir) else {}
	let mut pic := image.Image.new(200, 100, 3)
	pic.fill(20, 120, 200, 255)
	pic.set_rgba(10, 5, 255, 0, 0, 255)
	try image.write_file("{dir}/a.png", pic)

	let back := try image.read_file("{dir}/a.png")
	print("{back.w} x {back.h}")                // 200 x 100
	print(back.rgba(10, 5))                     // (255, 0, 0, 255)
	let small := image.resize(back, 50, 25, image.Filter.Lanczos3)
	try image.write_file("{dir}/small.jpg", small)
}
```

The name's ending chooses the format; what is in the file does when
reading. `image.decode(bytes)` and `image.encode(img, format)` work without
files.

| Format | Read | Written |
|---|---|---|
| PNG, APNG | yes | yes |
| JPEG | yes | yes, `encode_jpeg(img, quality)` |
| GIF, with its frames | yes | yes |
| BMP, PPM, PGM | yes | yes |
| WebP | yes | yes, `encode_webp(img, quality: 75)`, `encode_webp_lossless` |

Of an animated WebP the first frame is read, and none is written.
`encode_webp_small` gives the smaller of the two ways: for a drawing or a
screenshot, with few colours, it is often the lossless one. Transparency is kept
exactly in each. WebP holds at most 16383 pixels a side: over that the encoders give
no bytes, and `write_file` an error.

An `Image` is `w`, `h`, `ch` channels (1 grey, 2 grey and alpha, 3 RGB, 4
RGBA) and `px`, bytes row by row from the top left. `rgba` and `set_rgba`
work whatever the channels are; for speed go over `px`.

`resize`, `crop`, `rotate`, `rotate_by`, `flip`, `blur`, `sharpen`,
`adjust`, `grayscale`, `blend`, `convert(img, 4)` each give a new picture.

## Errors {#std-image.errors}

| Error | When |
|---|---|
| `ImageError.Unsupported(what)` | not a picture of these formats, a name with another ending, a variant that is not read, a picture too large for WebP |
| `ImageError.Corrupt(what)` | the file is damaged or cut short |
| an `io.IoError` | from `read_file`, `write_file` |

A pixel outside the picture panics, as an index outside an array;
`img.contains(x, y)` asks. A JPEG has no alpha: it is dropped.

## Not here {#std-image.not}

| Looked for | Is |
|---|---|
| lines, circles, text on a picture | make a [scene](#std-graphics) and `image.raster.fill_scene(img, scene, scale)` |
| charts | [std.plot](#std-plot) |
| SVG | [std.svg](#std-svg) |
| 16 bits a channel, HEIC, AVIF, TIFF | not in std |
