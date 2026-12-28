# std.video {#std-video}

`std.video` writes films: H.264 in MP4, and JPEG frames in AVI. `mete doc
std.video` lists every item.

```mete
const std := @import("std")
const avi := std.video.avi
const image := std.image
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-video-")
	defer fs.remove_all(dir) else {}
	let mut film := try avi.create("{dir}/a.avi", 32, 16, 10)
	for i in 0..5 {
		let mut frame := image.Image.new(32, 16, 3)
		frame.fill((i * 50) as u8, 0, 0, 255)
		try film.video(image.encode_jpeg(frame))
	}
	try film.finish()
	print(len((try avi.read_file("{dir}/a.avi")).frames))       // 5
}
```

| | AVI (`video.avi`) | MP4 (`video.mp4`) |
|---|---|---|
| a frame | a JPEG file's bytes | `video.h264.Encoder` makes it from a `h264.Frame` |
| size of the file | large, quick to write | small; what browsers and phones play |
| sound | PCM | AAC, from `audio.aac` |
| read | yes | no |

`finish` writes the end of the file: without it no player opens it. The
width and height of H.264 are even numbers. Playing and decoding H.264 are
not in std.
