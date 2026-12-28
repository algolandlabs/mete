# std.window {#std-window}

`std.window` opens a window on the screen, gives its events to the
program, and shows its pixels. It is the platform layer under a GUI: no
widgets, no layout; a toolkit is a package over it. macOS has it
(AppKit, opened when the first window opens, nothing linked) and Linux
(Wayland and X11, both spoken in Mete, no C library: [Linux](#std-window.linux)),
and iOS (UIKit) and Android ([phones](#std-window.phones));
on other systems `open` finds no display yet.

| Function | What it gives |
|---|---|
| `window.open(title, w, h)` | `WindowError!Window`: the content `w` x `h` points, in the middle of the screen, in front |
| `w.wait()` | the next event, waiting for it; `none` once the window is closed |
| `w.poll()` | the next event if there is one now, else `none` |
| `w.wait_for(ms)` | the next event within `ms` milliseconds, else `none` (an animation's frame) |
| `w.dark()`, `w.reduce_motion()` | whether the system is in dark mode, and whether it asks for less motion (macOS; false on Linux for now) |
| `w.size()`, `w.scale()`, `w.pixel_size()` | the content in points, pixels a point (2 on a Retina screen, 1.5 on a screen scaled so), the content in pixels |
| `w.show(img)` | an `image.Image` (gray, RGB or RGBA) as the content, stretched to it |
| `w.show(img, changed: areas)` | the same, only these `Area`s (pixels: `x`, `y`, `w`, `h`) differing from the last image shown: less to copy |
| `w.request_frame()` | one `Frame` event when the display next refreshes: [smooth frames](#std-window.frames); false where the system does not tell |
| `w.set_title(s)`, `w.close()`, `w.is_open()` | the title bar; closing; whether it is still open |
| `w.set_cursor(c)` | the pointer's shape over the content: [the pointer](#std-window.cursor) |
| `w.system()` | `"macos"`, `"ios"`, `"android"`, `"wayland"` or `"x11"`: which system shows the window |
| `w.view()` | the system's view, for a `std.gpu` surface: `NSView *` on macOS, `UIView *` on iOS, the place where the `ANativeWindow *` is on Android; the surface's (Wayland) or the window's (X11) id |
| `w.safe_area()` | the edges of the content to keep free, in points: [phones](#std-window.phones) |
| `window.connect()` | `WindowError!App`: the display, for [several windows](#std-window.several) |
| `app.open(title, w, h)` | another window, as `window.open` |
| `app.wait()`, `app.poll()`, `app.wait_for(ms)` | the next event of any window, with its window's id: `?(i64, Event)` |
| `w.id()` | the window's id, as `app.wait` gives it |
| `w.open_popup(x, y, w, h, kind)` | a `Menu` or a `Tooltip` at (`x`, `y`) of the content: [popups](#std-window.popups) |
| `app.clipboard()`, `app.set_clipboard(text)` (and on a `Window`) | the clipboard's text: [the clipboard](#std-window.clipboard) |
| `app.set_menu(menus)` | the application's menu, on macOS: [the menu](#std-window.menu); false where the system has none |
| `window.wake()` | from any thread: the loop's wait ends with a `Wake` event: [other threads](#std-window.wake) |
| `w.set_text_input(on)`, `w.set_text_area(x, y, w, h)` | the input method: [text input](#std-window.text-input) |
| `w.set_text_field(text, from, to)`, `w.set_text_kind(kind)` | for a phone's keyboard, that corrects words: [a phone's keyboard](#std-window.phone-keyboard) |
| `w.show_edit_menu(x, y)` | the system's menu to copy and paste, on iOS; false elsewhere |

`WindowError` is `NoDisplay`, `Busy` (the display is in use: another
`App`, or a window `window.open` made, is alive) or `BadSize(what)` (1 …
16384 points a side).

## The loop {#std-window.loop}

The program owns the loop: it asks for the next event and answers it.
`Redraw` is the first event of a window and comes again after a resize
or a new scale; the close button is `Close`, a request: the window
closes when the program calls `close`.

```mete {.fragment}
const std := @import("std")
const window := std.window
const graphics := std.graphics
const image := std.image

fn main() {
	let mut w := window.open("Salom", 320, 200) else |e| {
		print("no window: {e}")
		return
	}
	while true {
		let e := w.wait() else { break }
		match e {
			Close => w.close()
			Key(k) => print("{k} typed `{k.text}`")
			Redraw => {
				let pw, ph := w.pixel_size()
				let mut s := graphics.Scene.new(320.0, 200.0)
				s.text(graphics.Text{text: "Salom", x: 160.0, y: 100.0, anchor: graphics.Anchor.Middle})
				let mut img := image.Image.new(pw, ph, 4)
				image.raster.fill_scene(img, s, w.scale())
				w.show(img)
			}
			_ => {}
		}
	}
}
```

## Events {#std-window.events}

| Event | When |
|---|---|
| `Key(key)` | a key pressed, repeated or let go: a `term.KeyEvent`, as `std.term` reads the terminal's, so a program reads both alike; `key.text` is the text a press typed (none while Command or Control is held) |
| `Mouse(mouse)` | `Down`, `Up`, `Move` (over the content), `Drag` (anywhere, once begun on it): `x`, `y` in points from the content's top left, y down; the button, the modifiers |
| `Touch(touch)` | a finger on a touch screen: [phones](#std-window.phones) |
| `Scroll(dx, dy, precise)` | how far the content follows (up and left positive); `precise`: points from a trackpad, else lines from a wheel |
| `Resize(w, h)` | the content's new size in points (then `Redraw`) |
| `Redraw` | the content needs drawing |
| `Frame` | the display is about to refresh, after `request_frame` |
| `PointerLeft` | the pointer left the content (with no button held: a drag goes on outside it) |
| `FocusGained`, `FocusLost` | the window became, or stopped being, the one keys go to |
| `Close` | the close button was pressed |
| `Wake` | `window.wake()` was called: [other threads](#std-window.wake) |
| `Menu(id)` | an item of the application's menu was chosen: [the menu](#std-window.menu) |

On macOS, Option is `Mods.ALT` and Command `Mods.SUPER`; on Linux, Mod1
is `Mods.ALT` and Mod4 `Mods.SUPER`. A modifier key alone is
`KeyCode.Modifier(…)`, pressed and released.

## Phones {#std-window.phones}

On iOS and Android the same program has one window, the whole screen, whatever size
it asks for; a second one is `NoDisplay`. The program must be in an application
([how](#howto-targets.ios)), and on iOS open the window from the main thread: else
`NoDisplay` too.

A finger is `Touch(touch)`: `touch.id` tells the fingers apart from `Down` to `Up`,
`x` and `y` are points as a `Mouse`'s. `Cancel` in place of `Up` says that the
system took the finger for a gesture of its own: what it did is not to count.

The first finger is told as the mouse too, right after its `Touch`: its left button
`Down`, `Drag` and `Up`, then `PointerLeft`. So a program made for a mouse works,
and one that reads `Touch` leaves `Mouse` alone.

`w.safe_area()` has the `top`, `left`, `bottom` and `right` that the camera, the
round corners and the system's bar take: draw under them, but put nothing there to
read or press. Turning the phone is a `Resize` and a `Redraw`.

`FocusLost` comes when the program leaves the front. In the background the system
stops it and may end it without a word: keep then what must not be lost. The loop's
wait goes on when the program is in front again, with `FocusGained`. On Android other
tasks go on in the background; a GPU surface has no frames there
(`get_current_texture` fails), and goes on by itself with the next window.

A point is seldom a whole number of pixels on Android (2.625): `w.pixel_size()` is
exact, `w.size()` rounded. The key and the gesture that go back are the key `Esc`.
`Close` comes when the system ends the application: the program has a second for it.
An application of Android ends when `main` returns, and `print` writes to the system's
log (`adb logcat -s Mete`).

On iOS `w.set_text_input(true)` brings the keyboard on the screen, `false` takes it
away. What it types is `Text`; its keys that end a line and delete are the keys `Enter`
and `Backspace`. While it is there `w.safe_area().bottom` is what it covers, and a
`Redraw` tells of the change. More of it: [a phone's keyboard](#std-window.phone-keyboard).
`w.set_full_screen(true)` hides the bars of the system, and the first swipe from an edge
is the program's. `app.notify` and `app.set_badge` (a number) ask the user the first
time; `app.choose_file` shows the system's files and gives a copy of the one chosen, or a
folder, but does not ask where to save (`NoDialog`). `Frame` comes 120 times a second
where the screen has them, if the `Info.plist` allows it
(`CADisableMinimumFrameDurationOnPhone`). When a GPU surface has its frames waiting in a
row, one `Frame` is left out now and then, so that each is seen sooner. `show` with `changed` copies only that.

In the background a program stands still at its wait, and goes on when it is in front
again; `FocusLost` came before, the time to keep what is to be kept. One whose
`Info.plist` has `audio` or `location` in `UIBackgroundModes`, and that plays, records or
follows a way, goes on: it gets its events but `Redraw` and `Frame`, and its waits end in
time. It draws nothing then: the system ends a program whose GPU works in the background.

On Android keys come from a keyboard joined to the phone: the keyboard on the screen, the
input method and notifications are not there yet. Popups and menus are on neither.

## Smooth frames {#std-window.frames}

What scrolls or moves is smooth when each refresh of the display gets one
frame. A program that changed something calls `w.request_frame()`, goes on
taking events, and draws at `Frame`, once for all that changed before it;
while it moves it asks again each time. `request_frame` is true when the
`Frame` will come (macOS 14: the window's display link, 120 a second on
such a display; Wayland: the compositor's frame callback) and false where
the system does not tell (X11, older macOS): the program then draws when
no event waits, or by `wait_for`. The `Frame` of a window that is hidden
may come only when it is seen again.

```mete {.fragment}
match e {
	Scroll(_, dy, _) => {
		y -= dy
		w.request_frame()
	}
	Frame => w.show(draw(y))
	_ => {}
}
```

## The pointer {#std-window.cursor}

`w.set_cursor(c)` sets the pointer's shape while it is over the content;
the title bar and the edges keep the system's (and on Wayland, where
std.window draws the frame, its edges show the resize arrows). A window
starts with `Arrow`.

| `window.Cursor` | Shown |
|---|---|
| `Arrow` | the system's arrow |
| `Text` | an I-beam: text to select or type into |
| `Hand` | a pointing hand: a link, a button |
| `Crosshair` | a cross |
| `Wait` | busy (the pointer still works) |
| `Move` | something to move: four arrows, or an open hand where the system has none |
| `NotAllowed` | a struck circle |
| `ResizeNS`, `ResizeEW` | resizing up and down, left and right |
| `ResizeNWSE`, `ResizeNESW` | resizing along a diagonal: top left to bottom right, top right to bottom left |
| `Hidden` | nothing |

Where the pictures come from: macOS, `NSCursor`'s public cursors (the
diagonals are macOS 15's frame-resize cursors, else the crosshair;
AppKit has no public wait or four-way cursor: `Wait` is the arrow,
`Move` the open hand). Wayland, the compositor's shapes when it offers
cursor-shape-v1; else the Xcursor theme (`XCURSOR_THEME`,
`XCURSOR_SIZE` points times the scale, `XCURSOR_PATH`, else
~/.local/share/icons, ~/.icons, `XDG_DATA_DIRS`' icons, and the themes
they inherit); else pointers std.window draws. X11, the same theme as
colour cursors through the RENDER extension, else the server's cursor
font.

## Other threads {#std-window.wake}

The loop waits for the system's events. A task that has something for it
puts it in a channel and calls `window.wake()`, which any thread may: the
wait ends with a `Wake` of the program's first window, one for all the
calls made before it is taken. With no window open nothing happens.

```mete {.fragment}
let found := task.Channel[str].new(capacity: 8)
let _worker := task.thread(fn() {
	found.send(search())
	window.wake()
})
// in the loop:
match e {
	Wake => {
		while true {
			let s := found.try_recv() else { break }
			show(s)
		}
	}
	_ => {}
}
```

## The application's menu {#std-window.menu}

`app.set_menu(menus)` shows `menus` at the top of the screen on macOS, in
place of those before. The application's own menu (About, Hide, Quit) is
added before them and Window after them. It is true there and false on X11
and Wayland, which have no such menu: the program draws its own.

```mete {.fragment}
let command := term.Mods{bits: term.Mods.SUPER}
app.set_menu([..][window.Menu{title: "File", items: [..][
	window.MenuItem{label: "Save", id: 1, key: term.KeyCode.Char('s'), mods: command},
	window.MenuItem{separator: true},
	window.MenuItem{label: "Wrap lines", id: 2, checked: true},
]}])
```

An item chosen, by the pointer or its key, is `Menu(id)`, an event of the
window the keys go to; its key is then no `Key` event, nor is that of an
item not `enabled`. An item with `items` opens them as a submenu. While a
popup is open the keys are the popup's. The application menu's Quit is a
`Close` of every window, so the program decides, as with the close button;
with `app.set_menu(menus, quit: 9)` it is `Menu(9)` instead.

## Several windows {#std-window.several}

`window.open` connects to the display for one window. For more, the
program connects once (`window.connect()`, one `App` a process) and
opens its windows through the app. `app.wait()` gives the next event of
any of them with the window's id; `w.wait()` still gives only `w`'s,
the others' kept for them, so a part of a program may own a window and
its loop. Closing one window leaves the others; the display closes
when the app and its windows have all ended.

```mete {.fragment}
const std := @import("std")
const window := std.window

fn main() {
	let mut app := window.connect() else |e| {
		print("no display: {e}")
		return
	}
	let mut a := app.open("a", 320, 200) else |e| panic("{e}")
	let mut b := app.open("b", 240, 160) else |e| panic("{e}")
	while a.is_open() or b.is_open() {
		let id, e := app.wait() else { break }
		let w := if id == a.id() { "a" } else { "b" }
		match e {
			Close => if id == a.id() { a.close() } else { b.close() }
			Key(k) => print("{w}: {k}")
			_ => {}
		}
	}
}
```

### Popups {#std-window.popups}

`w.open_popup(x, y, w, h, kind)` opens a window without a frame, its top
left at (`x`, `y`) of `w`'s content (points), above it and moving with
it. It is a `Window` (its events, `show`, `close`), closed with its
parent. A popup that would leave the screen is moved onto it.

| `window.PopupKind` | |
|---|---|
| `Menu` | takes the keys (and on X11 and Wayland the pointer); a press outside it closes it: it hears `Close` and is closed already (`wait` gives `none` after). One menu at a time: a new one closes the last |
| `Tooltip` | takes nothing: the pointer goes through it, the keys stay with its parent |

A popup has no focus of its own: its parent keeps `FocusGained` while a
menu has the keys. A release whose press was not on the menu (the click
that opened it) is not the menu's.

On macOS and Wayland a popup is see-through by its pixels' alpha, for
round corners and a shadow it draws itself: `show` takes RGBA whose
colours are weighted by their alpha, as `std.image.raster` draws onto an
empty image. On X11 alpha is not blended. The system draws no
shadow or line around a popup.

On macOS a popup is a borderless child window; a menu has the keys
while it is open, and a press anywhere else, or the app's going to the
background, closes it. A second window there opens a little down and
right of the last. Linux: [below](#std-window.linux).

## Text input {#std-window.text-input}

A key's `text` is what it typed: a letter, a dead key's accent on the
next one, a Compose sequence's text (`<Multi_key> <a> <e>` types `æ`;
the keys of a sequence type nothing until it ends). On Linux the
sequences are the user's Compose file's: `$XCOMPOSEFILE`,
`~/.config/XCompose`, `~/.XCompose`, else the locale's; macOS composes
its dead keys itself.

An input method (Japanese, Chinese, Korean) composes text from several
keys and shows candidates to choose from. It is off until
`w.set_text_input(true)`, so a game's keys stay keys. On, the window
hears:

| Event | |
|---|---|
| `Preedit(text, cursor)` | the text being composed, to be shown where the text goes (underlined, as a rule), the cursor `cursor` characters into it; `Preedit("", 0)` ends it |
| `Text(text)` | the text the input method gave: insert it |

The keys the input method takes are not `Key` events; the others are,
as before. `w.set_text_area(x, y, w, h)` says where the text being
typed is (content points), and the input method shows its candidates
beside it.

```mete {.fragment}
w.set_text_input(true)
match e {
	Preedit(t, _) => marked = t
	Text(t) => line = "{line}{t}"
	Key(k) => line = "{line}{k.text}"
	_ => {}
}
w.set_text_area(caret_x, caret_y, 2, 20)
```

macOS: the system's input sources (NSTextInputClient); with text input
on, its dead keys are composed text too (`Preedit("´")`, then
`Text("é")`). Wayland: zwp_text_input_v3 (GNOME, KDE, Sway; Weston has
none). X11: XIM, with the input method `XMODIFIERS` names
(`@im=fcitx`, `@im=ibus`): `Preedit` where it lets the program show
the text being composed (on-the-spot; Fcitx 5's `UseOnTheSpot`), else
it shows it itself at the text area and only `Text` comes; a key's
release is a `Key` event even when its press was the input method's
(as on macOS). Without `XMODIFIERS`, keys stay keys.

### A phone's keyboard {#std-window.phone-keyboard}

On iOS Chinese and Japanese are composed as above, with no more said. To correct a
word the keyboard must read it, and the text is the program's. So the program says it,
with the selection, after each change of it, whoever made it:

```mete {.fragment}
w.set_text_kind(window.TextKind.Prose)
w.set_text_input(true)
w.set_text_field(text, from, to)
match e {
	Text(t) => put(from, to, t)
	Replace(a, b, t) => put(a, b, t)
	Select(a, b) => select(a, b)
	_ => {}
}
```

All places are characters, and two equal ones are the caret. `Replace` puts a text in
place of what is between two of them, the caret after it: a corrected word, or a
selection that makes room for a composed text. Text that is being composed (`Preedit`)
is not a part of what the program says. Of a long text the paragraph of the caret is
enough. The kinds: `Plain` (letters as they are typed, the default), `Prose` (capitals,
corrections), `Number`, `Decimal`, `Phone`, `Email`, `Url`, `Password`.

A finger that glides over the space bar comes as the arrow keys.
`w.show_edit_menu(x, y)` opens the system's menu at a point: what is chosen comes as the
keys `Super+c`, `Super+x` and `Super+a`, and what is pasted as `Text`, for which the
system does not ask the user again.

## The clipboard {#std-window.clipboard}

`app.clipboard()` gives the clipboard's text (`none` when it holds no
text), `app.set_clipboard(text)` puts text there; a `Window` has the
same two (a closed one gives `none`). No window is needed on macOS and
X11; Wayland tells only the client with the keyboard's focus what the
clipboard holds, so there one of the app's windows must have it.

```mete {.fragment}
let mut app := try window.connect()
app.set_clipboard("copied from Mete")
print(app.clipboard() else "(no text)")
```

Text the program puts there stays the clipboard's while the program
runs and reads its events (`wait`, `poll`): another program asks it for
the text then; it is gone when the program ends. Only text for now, and
only the clipboard (not X11's primary selection, the text last
selected).

On macOS the general pasteboard; on X11 the CLIPBOARD selection (UTF-8,
Latin-1 for an old program; a large text handed on in pieces); on
Wayland the seat's data device (reading waits until the other program
has written it all).

## Linux {#std-window.linux}

`open` takes a Wayland compositor when `WAYLAND_DISPLAY` names one that
answers, else the X server `DISPLAY` names, else gives `NoDisplay`; the
order SDL and winit choose. `w.system()` says which it took. One
connection holds all of an app's windows.

- **Popups.** On Wayland an `xdg_popup`: the compositor places it,
  flipping and sliding it onto the screen (a client does not know where
  its windows are); Weston does not, so there a popup may be cut. A
  menu grabs the seat; a press on another of the app's windows closes
  it as a press elsewhere does. On X11 an override-redirect window
  (no window manager frames it), slid onto the screen by std.window; a
  menu grabs the pointer and the keyboard.

- **Keys.** On Wayland the compositor sends its keymap (XKB's text);
  std.window reads it (layouts and their groups, Shift, Caps Lock,
  AltGr's levels, the keypad and Num Lock, dead keys putting their
  accent on the next letter) and repeats a held key at the compositor's
  rate. On X11 the server's keyboard map is read, and read again when it
  changes, through XKB (its group, a held key's repeats). Compose
  sequences are read on both: [text input](#std-window.text-input).
- **The title bar.** Where the compositor draws none (it offers no
  xdg-decoration, as Weston and GNOME), the window draws its own: the
  title, minimize, maximize and close buttons, the bar to move the
  window by (a double click maximizes it, the right button opens the
  compositor's menu), the edges and corners to resize it. The program
  sees only its content: `size`, the pointer's places and `show` leave
  the frame out. Its edges show the resize arrows.
- **Pixels.** X keeps no window's pixels: std.window keeps the last
  image shown and puts it back itself, so a program draws only on
  `Redraw`, as on macOS and Wayland. On Wayland a frame is written into
  a buffer the compositor has given back (three at most), and frames go
  out as fast as the compositor shows them: `show` never waits, a frame
  shown while the last is not yet on the screen replaces the one kept,
  and the last one kept goes out when the compositor is ready.
- **The scale.** Pixels a point, fractional ones too (1.25, 1.5):
  `pixel_size()` is the size times the scale, rounded. Wayland: the
  compositor's fractional scale where it offers one
  (wp_fractional_scale_v1 with wp_viewporter: sway, KDE, GNOME), the
  window's pixels then the screen's one for one; else its whole
  preferred scale, else the largest of the screens' the window is on. A
  new one is a `Redraw`, and the title bar is drawn at it. X11:
  `GDK_SCALE` (whole), else the resources' `Xft.dpi` over 96 (144 is
  1.5; as desktops set it), read when the window opens. An image not of
  `pixel_size()` is stretched to it on Wayland.
