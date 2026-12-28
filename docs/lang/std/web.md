# std.web {#std-web}

`std.web` is the page a program compiled to WebAssembly runs in: its
elements, canvas, requests, timers, storage. It works only with the `web`
profile; [the page](#wasm.std-web) explains how to build and load one.
`mete doc std.web` lists every item.

```mete {.skip}
const web := @import("std").web

pub fn start() {
	let button := web.dom.get("go") else { return }
	button.on("click", fn(_e: web.dom.Event) {
		web.dom.set_title("clicked")
	})
}
```

| Module | Is |
|---|---|
| `web.dom` | elements: `get(id)`, `query(css)`, `create(tag)`, text, attributes, events |
| `web.canvas` | drawing in 2D: `canvas.get(id)`, `fill_rect`, `arc`, `fill_text`, pictures, pixels |
| `web.http` | requests, through the browser's `fetch` |
| `web.timer`, `web.console` | later, again; `console.log` |
| `web.location`, `web.storage` | the address, `localStorage` |
| `web.js` | any JavaScript value, for what has no function here |
| `web.State` | state shared by callbacks |

What may not be there is an optional: `dom.get("x")` is `none` when no
element has that id. A promise that fails is a `web.JsError`.
