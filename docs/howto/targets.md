# Build for another system {#howto-targets}

| For | From | Command |
|---|---|---|
| this machine | | `mete build --release` |
| WebAssembly in a page | any | `profile = "web"` in the `[[bin]]`, `mete build` |
| WebAssembly as a command | any | `mete build --profile wasi` |
| Windows, x86-64 | any | `mete build --target x86_64-windows-gnu` |
| a Mac with an Intel processor | an arm64 Mac | `mete build --target x86_64-apple-macos` |
| Linux, x86-64 | any | `mete build --target x86_64-unknown-linux-gnu` |
| Linux, 64-bit Arm | any | `mete build --target aarch64-unknown-linux-gnu` |
| a microcontroller | any | [profiles](#profiles.bare-targets) |

## For Linux {#howto-targets.linux}

```text
$ mete build --release --target x86_64-unknown-linux-gnu -o server main.mete
$ scp server host:
```

Nothing of Linux's is needed on the machine that builds. A program without C
code links nothing of the system, so the one file runs in every distribution.
One that declares and calls a function of the C library's (`extern fn puts`)
needs glibc where it runs.

What is built only on Linux yet, there or in a container of it, is C: a
project with `[c] sources` or a library in `[c] link`, and `@cImport`; and
`mete build --lib`. Each is [E0018](../errors/E0018.md).

## In a web page {#howto-targets.web}

```toml
[package]
name = "calc"
version = "0.1.0"

[[bin]]
name = "calc"
entry = "calc.mete"
profile = "web"
```

```mete {.fragment}
export fn greet(name: str) -> str {
	"Salom, {name}!"
}
```

`mete build` writes `calc.wasm`, `calc.js` and `calc.d.ts` into
`build/web/dev/`; the page then says:

```js
import { load } from "./calc.js"
const calc = await load()
calc.greet("Ali")                         // "Salom, Ali!"
```

Files are loaded through a server, not `file://`. More:
[WebAssembly](#wasm).
