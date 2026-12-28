# std.audio {#std-audio}

`std.audio` is sound: files, effects, and playing it. `mete doc std.audio`
lists every item.

```mete
const std := @import("std")
const audio := std.audio
const math := std.math
const fs := std.fs

fn main() -> ! {
	let dir := try fs.create_temp_dir("docs-audio-")
	defer fs.remove_all(dir) else {}
	// One second of a 440 Hz tone.
	let mut tone := audio.Sound.new(44100, 1, 44100)
	for i in 0..tone.frames() {
		let v := math.sin(i as f64 * 440.0 * 2.0 * math.PI / 44100.0)
		tone.data[i] = (v * 0.3 * 2147483647.0) as i32
	}
	try audio.write_file("{dir}/a.wav", tone)

	let back := try audio.read_file("{dir}/a.wav")
	print("{back.rate} Hz, {back.seconds()} s")     // 44100 Hz, 1.0 s
	print(audio.resample(back, 48000).frames())     // 48000
}
```

A `Sound` is `rate`, `channels` and `data`: samples of 32 bits, the
channels one after another in each frame, so channel `c` of frame `f` is
`data[f * channels + c]`.

| You want | Take |
|---|---|
| WAV, AIFF, FLAC read | `audio.read_file`, `audio.decode(bytes)` |
| WAV, FLAC, AAC written | `audio.write_file`, `audio.flac.encode`, `audio.aac.encode_adts` |
| MP3 written | `audio.mp3.encode(s, 192000, title: "Song")`, or `audio.mp3.encode_vbr(s, 2)`: a variable rate, quality 0 (best) to 9 |
| Opus written | `audio.opus.encode_ogg(s, 96000, title: "Song")`: an `.opus` file of about that many bits a second |
| another rate, other channels | `audio.resample`, `audio.channels(s, 2)` |
| filters, reverb, delay, compressor, loudness | `audio.fx`, on channels of `f64` |
| to play it | below |

## Playing {#std-audio.play}

```mete {.skip}
const audio := @import("std").audio

fn main() -> ! {
	let sound := try audio.read_file("song.wav")
	let mut out := try audio.device.open(sound.rate, sound.channels)
	try out.write(sound)
	out.drain()
}
```

`write` waits while the card has enough; `drain` waits until all has been
heard. Without it the program ends and the sound with it. One output is
open at a time. `out.latency()` is the time until a sample written now is heard: what
waits in the output, and what the card holds. On iOS the card holds about 20 ms.

On iOS a call or an alarm takes the sound away; it is started again when that is over or
when the application is in front again. The switch at the phone's side silences it, and
it stops in the background, unless the `Info.plist` has `audio` in `UIBackgroundModes`.

Where this package has no way to the sound card (Linux)
`device.open` is an error. `device.open_virtual` is an output with no card, for
tests.

`AudioError.Unsupported(what)` is a file of another format (MP3 and Ogg
are not read), `Corrupt` a damaged one.

## Recording {#std-audio.record}

```mete {.fragment}
let mut mic := try audio.input.open(48000, 1)
while recording {
	keep(mic.read_samples())
}
mic.close()
```

`read_samples` gives what came since the last time, from -1 to 1, often nothing: it does
not wait. The program has half a second to take it; `mic.lost()` counts what it did not.
The user is asked the first time, and `mic.is_allowed()` is `none` until the answer. It
works on iOS, where the `Info.plist` must say what for (`NSMicrophoneUsageDescription`),
together with an output; elsewhere `open` is an error.
