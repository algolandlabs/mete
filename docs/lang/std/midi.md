# std.midi {#std-midi}

`std.midi` sends notes to synthesizers and music programs. `mete doc
std.midi` lists every item.

```mete {.skip}
const std := @import("std")
const midi := std.midi

fn main() -> ! {
	print(midi.outputs())
	let mut out := try midi.open("IAC")
	try out.note_on(0, 60, 100, at: 0.0)
	try out.note_off(0, 60, at: 0.5)
	std.time.sleep(std.time.Duration.secs(1))
	out.close()
}
```

Channels are 0 to 15, keys and velocities 0 to 127; key 60 is middle C.
`at` is seconds on the output's clock: send notes ahead of time and they
sound evenly. `midi.virtual(name)` makes a source that other programs see.

`midi.note_on`, `midi.control` and their like make the bytes of a message
with no device:

```mete
const midi := @import("std").midi

fn main() {
	print(midi.note_on(0, 60, 100))             // [144, 60, 100]
}
```

Devices work on macOS; elsewhere `outputs()` is empty and `open` an
error. Reading MIDI files and input are not in std.
