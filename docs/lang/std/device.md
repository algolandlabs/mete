# std.device {#std-device}

`std.device` is what a device in the hand has beyond a window: what is felt,
how it is held, gamepads, a screen that stays on, the camera, where it is, its
owner's yes, and what is kept secret. `mete doc std.device` lists every item.

```mete {.skip}
const std := @import("std")
const device := std.device
const window := std.window

fn main() -> ! {
	let mut w := try window.open("Marble", 400, 800)
	let _ := device.keep_awake(true)
	let motion := device.Motion.open()
	let _ := w.request_frame()
	while true {
		let e := w.wait() else break
		if e == window.Event.Frame {
			if let m := motion {
				print(m.read())
			}
			let _ := w.request_frame()
		}
	}
}
```

It works on iOS. Elsewhere each `open` is `none` and `keep_awake` false: a
program asks, and goes on without. All of it is for the thread that has the
window.

## What is felt {#std-device.haptics}

`hand.tap(kind)` is a tap as the system's own controls do it: `Tick` for a
wheel of choices, `Light` to `Rigid` for things that meet (with a `strength`),
`Success`, `Warning` and `Error` for how something ended.
`hand.buzz(strength, sharpness, seconds)` lasts. Open it before the game
starts: that takes longer than a frame, a tap does not. An iPad and the
simulator have none.

## How it is held {#std-device.motion}

`motion.read()` is the newest sample, up to 100 a second: `gravity` (where down
is), `push` (without gravity), `turn` (how fast) and `attitude`. The axes are
the screen's as it is held, in landscape too: `x` to its right, `y` to its top,
`z` out of it. The sensors run until the `Motion` ends.

## Gamepads {#std-device.gamepads}

`pads.read()` gives all that are connected as they are now: their sticks,
triggers and buttons by Xbox's names, whoever made them. Ask once a frame. The
`id` stays the same while one is connected; `pads.buzz(id, ...)` shakes it, if it can.

## What the user is asked for {#std-device.asked}

The camera, the place, the microphone (`std.audio.input`) and the face are asked for
when a program first opens them. The user reads why, in the words of the application's
`Info.plist`; without them `open` is `none`:

| | Key |
|---|---|
| `Camera` | `NSCameraUsageDescription` |
| `Location` | `NSLocationWhenInUseUsageDescription` |
| `Confirm` | `NSFaceIDUsageDescription` |
| the microphone | `NSMicrophoneUsageDescription` |

`is_allowed()` is `none` until the answer. Nothing here waits: with each answer, picture
and place the window gets a `Wake`, and the program reads.

## The camera {#std-device.camera}

```mete {.fragment}
let mut camera := device.Camera.open(front: false, height: 720) else return
match e {
	Wake => if let picture := camera.read() {
		w.show(picture.image())
	}
	_ => {}
}
```

`read` gives the newest picture, upright. Its `bytes()` are the camera's own memory, not
copied: rows of `stride` bytes, blue, green, red and 255, as a texture `Bgra8Unorm` takes
them. `image()` is a copy. The front camera is a mirror. One camera runs at a time,
until the `Camera` ends.

## The place {#std-device.place}

`device.Location.open(meters: 100.0)` measures until it ends; the coarser, the less it
takes of the battery. `read()` is the newest `Fix`: `lat` and `lon` in degrees, `within`
so many meters, and `altitude`, `speed` and `course` when they are known.

## The owner, and secrets {#std-device.owner}

`device.Confirm.open("Shows your notes")` asks for the face, the finger or the passcode;
`answer()` is `none`, then whether it was the owner.

`device.set_secret(name, bytes)` keeps a password or a key in the Keychain, for this
program on this device only; `secret(name)` reads it and `drop_secret(name)` forgets it.
Secrets stay when the application is removed. The simulator keeps none (`set_secret`
is false), and has no camera.
