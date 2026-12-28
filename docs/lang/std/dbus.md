# std.dbus {#std-dbus}

`std.dbus` talks to the desktop of Linux and its services over D-Bus.
`mete doc std.dbus` lists every item.

```mete {.skip}
const dbus := @import("std").dbus

fn main() -> ! {
	let mut bus := try dbus.session()
	let names := try bus.call("org.freedesktop.DBus", "/org/freedesktop/DBus",
		"org.freedesktop.DBus", "ListNames", "", [])
	print(names)
	bus.close()
}
```

A call names the destination, the object's path, the interface and the
method; then the signature of the arguments (`"su"`: a text and a `u32`)
and the arguments as `dbus.Value`s. `bus.add_match(rule)` and
`bus.signals(wait_ms)` receive signals, `bus.request_name`, `bus.calls`
and `bus.reply` offer an object of your own.

`dbus.session()` fails with a `DbusError` where there is no session bus:
on a server, on macOS and Windows. A service's own refusal is a
`DbusError` too, with its name.
