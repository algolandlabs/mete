# Build for another system {#howto-targets}

| For | From | Command |
|---|---|---|
| this machine | | `mete build --release` |
| WebAssembly in a page | any | `profile = "web"` in the `[[bin]]`, `mete build` |
| WebAssembly as a command | any | `mete build --profile wasi` |
| WebAssembly with the network (WASI 0.2) | any | `mete build --profile wasip2` |
| Windows, x86-64 | any | `mete build --target x86_64-windows-gnu` |
| a Mac with an Intel processor | an arm64 Mac | `mete build --target x86_64-apple-macos` |
| Linux, x86-64 | any | `mete build --target x86_64-unknown-linux-gnu` |
| Linux, 64-bit Arm | any | `mete build --target aarch64-unknown-linux-gnu` |
| iPhone and iPad | any | `mete build --target aarch64-apple-ios` |
| the simulator of iOS | any | `mete build --target aarch64-apple-ios-sim` |
| Android, 64-bit Arm | any | `mete build --target aarch64-linux-android` |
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

## For iOS {#howto-targets.ios}

```text
$ mete build --target aarch64-apple-ios-sim -o hello main.mete
$ xcrun simctl spawn booted $PWD/hello
```

The program asks for iOS 16 or later. `std.os.name()` is `"ios"`, and a file
`name_ios.mete` is the version of `name.mete` for both the device and the
simulator. Nothing of Xcode is needed to build; the simulator comes with it.

What is written is a program, not an app: a device starts only one that is in an
`.app` and signed for it, and only one in an `.app` opens a window
([phones](#std-window.phones)). `mete run` and `mete test` do not start
programs of iOS.

Where another linker makes the app, Xcode's with its own code beside the program's,
`mete build --object --target aarch64-apple-ios -o hello.o` writes the program's
object, with its `main`. A project with C files has more than one object, and is
[E0018](../errors/E0018.md) there.

## For Android {#howto-targets.android}

```text
$ mete build --target aarch64-linux-android -o hello main.mete
$ adb push hello /data/local/tmp/ && adb shell /data/local/tmp/hello
```

The program runs on Android 10 or later, on phones with pages of 16 KB too.
`std.os.name()` is `"android"`, and a file `name_android.mete` is the version of
`name.mete` for it (`name_unix.mete` is Android's too, `name_linux.mete` is not).
Nothing of Android's SDK or NDK is needed to build; `adb` comes with the SDK.

A program that declares and calls a C function (`extern fn puts`) links Android's
own C library; any other is one file that asks only the kernel. Names are looked up
by the system, which knows the network in use; the zones, the machine's zone and the
trusted certificates are Android's.

`mete build --lib` writes a `.so` that an application may load. Of a program with a
`main` that opens a window ([phones](#std-window.phones)) it is the whole application:

```text
$ mete build --lib --target aarch64-linux-android -o game main.mete
```

Put `libgame.so` into an APK as `lib/arm64-v8a/libgame.so`, with a manifest whose
activity is Android's own `android.app.NativeActivity` and names the library
(`android.app.lib_name`: `game`). It needs no Java: `android:hasCode="false"`. The APK
itself is not made here. C in the project is not there for Android yet. `mete run` and
`mete test` do not start programs of Android.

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
