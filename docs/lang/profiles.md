# Profiles {#profiles}

Level: advanced. Read first: [modules](#modules).

A profile says what a program can count on: an operating system, a
heap, threads, I/O. The same language builds a desktop tool, a server
and firmware for a microcontroller; the profile picks which runtime is
linked and which parts of std exist.

A profile never changes what code means. A file that needs nothing (no
heap, no threads, no I/O) compiles in every profile and means the same
in each.

## The switches {#profiles.switches}

A profile is a set of switches. `bare`, `app` and `server` are built-in
presets; `web`, `wasi` and `wasip2` are the [WebAssembly](#wasm) ones.

| Switch | `bare` | `app` | `server` |
|---|---|---|---|
| `os` | none | host OS | host OS |
| `heap` | none | auto | auto |
| `threads` | none | os | green |
| `io` | none | blocking | event |
| `sched` | - | - | throughput |
| `panic` | handler | trace | trace |
| `float` | hard | hard | hard |
| `entry` | user | main | main |

What the values mean:

| Switch | Value | Meaning |
|---|---|---|
| `heap` | `auto` | a default allocator is in `context.allocator` |
| | `manual` | allocation is allowed, but the program must set `context.allocator` itself (a fixed buffer, for example) |
| | `none` | any allocation is a compile error |
| `threads` | `os` | `task.spawn` (std.task, std.par) uses OS threads |
| | `green` | green tasks, plus OS threads for `task.thread` / `task.blocking` |
| | `workers` | a `web` module's: green tasks, and web workers for std.par ([workers](#wasm.workers)) |
| | `none` | neither |
| `io` | `blocking`, `event`, `none` | what `context.io`, `std.fs` and `std.net` work on |
| `sched` | `throughput` | a woken task runs next on the worker that woke it; a busy task keeps its worker for 10 ms (as in Go) |
| | `fair` | tasks run in the order they became ready; a busy task gives its worker up after 1 ms; work stays on few workers so the others sleep (as in BEAM) |
| `panic` | `trace` | print the message and a trace, exit |
| | `abort` | stop at once, print nothing (smallest code) |
| | `handler` | call `on_panic(msg)` from the entry file (`on_panic(msg, at)` also gets the place) |
| `float` | `hard` | use the FPU |
| | `soft` | floats in software (no FPU) |
| | `none` | any `f32` / `f64` is a compile error |
| `entry` | `main` | the std runtime calls `main` |
| | `user` | no runtime: the program provides its own start code |

`METE_SCHED=fair` in the environment overrides `sched` at run time. The
`web` profile has `threads = green` on WebAssembly's one thread, with no
OS threads ([tasks in a web module](#wasm.tasks)).

## Choosing a profile {#profiles.manifest}

`mete.toml` names the profile of the package, and each `[[bin]]` may
name its own. A custom profile `[profile.x]` starts from a preset with
`base` and changes single switches; it can also name the `target`
triple and a `link_script`.

One project, two programs: firmware for an STM32F4 microcontroller and a
command-line tool for the desktop, both using the same `crc.mete`:

```toml
[package]
name = "profiles_demo"
version = "0.1.0"
profile = "app"                 # default for anything below that doesn't say

[[bin]]
name = "blink"
entry = "blink.mete"
profile = "stm32"

[[bin]]
name = "crc"
entry = "cli.mete"              # uses the package profile: app

[profile.stm32]
base = "bare"
target = "thumbv7em-none-eabihf"    # ARM Cortex-M4 with FPU
heap = "manual"                     # allowed, but only from our own buffer
float = "hard"
panic = "handler"
link_script = "stm32f4.ld"          # where flash and RAM are
```

- `mete build` builds every `[[bin]]` with its profile.
- `mete build --bin crc --profile server` overrides it for one build.
- `--dev` / `--release` is a separate switch and works with every
  profile.

## Targets without an OS {#profiles.bare-targets}

A profile with `os = none` (`bare`) builds for a `target` triple whose
OS part is `none`: `<output>.elf` and the flat image `<output>.bin`,
placed by the `link_script`.

**Not in this version yet:** such a program is checked (`mete check`, `mete
test` on this machine), and `mete build` refuses the target.

| Target | CPU | `float` |
|---|---|---|
| `thumbv7em-none-eabihf` | ARM Cortex-M4 with its FPU | the triple decides: `hf` has the FPU |
| `thumbv7em-none-eabi`, `thumbv7m-none-eabi`, `thumbv6m-none-eabi` | Cortex-M4 without the FPU, M3, M0 | as above |
| `aarch64-unknown-none` | 64-bit Arm (Armv8-A), such as a kernel on QEMU's `virt` | `hard`: the code may use the FP / SIMD registers, the program turns the FPU on first; `none`: it never touches them, so an exception entry need not save them; `soft` is an error |

On 64-bit Arm the code never makes an unaligned access: before the MMU
is on, all memory is device memory, where one faults. The program's
first instruction is its own: an `export fn` that is `@naked`
([naked functions](#lowlevel.naked)) sets the stack and calls Mete code,
and `ENTRY(...)` in the linker script names it.

## Code for every profile {#profiles.shared}

`crc.mete` uses no heap, no threads and no I/O, so it compiles in every
profile, from `bare` firmware to a `server`. Its table is computed by
the compiler: on the microcontroller it is stored in flash, and nothing
runs at startup.

```mete
const TABLE := build_table()

fn build_table() -> [256]u32 {
	let mut t: [256]u32
	for i in 0..256 {
		let mut c := i as u32
		for _ in 0..8 {
			c = if c & 1 == 1 { 0xEDB8_8320 ^ (c >> 1) } else { c >> 1 }
		}
		t[i] = c
	}
	t
}

/// CRC-32 (IEEE) of `data`.
pub fn crc32(data: []u8) -> u32 {
	let mut c: u32 = 0xFFFF_FFFF
	for b in data {
		c = TABLE[((c ^ b as u32) & 0xFF) as i64] ^ (c >> 8)
	}
	c ^ 0xFFFF_FFFF
}

fn main() {
	print(crc32("".bytes()))                            // 0
	print(crc32("123456789".bytes()) == 0xCBF4_3926)    // true
	print("{crc32("123456789".bytes()):08x}")          // cbf43926
}
```

The desktop tool (`cli.mete`, profile `app`) has a heap, files and
printing:

```mete {.fragment}
const os := @import("std").os
const fs := @import("std").fs
const crc := @import("crc.mete")

fn main() -> ! {
	let args := os.args()
	let path := args.get(1) else {
		print("usage: crc <file>")
		return
	}
	let data := try fs.read_bytes(path)         // [..]u8 on the heap: fine in `app`
	print("{crc.crc32(data):08x}  {path}")
}
```

## Asking the profile {#profiles.builtin}

Libraries can ask what is available, at compile time, through
`@import("builtin").profile`; its switches are enums
(`builtin.Io.None`, `builtin.Threads.None`, ...).

The profile's errors are about code that can run. An `if` that tests a
`const` alone goes one way, known when the program is built, and what
its other side would need is not needed: `if TASKS { task.spawn(work) }
else { work() }` is fine without threads. A condition that only
contains the constant (`if TASKS and n > 8`) is computed when the
program runs, so both sides count. A function made into a value (a
closure, a function's name) counts as called where it is made, whoever
calls it later.

```mete
const builtin := @import("builtin")
const task := @import("std").task

const TASKS := builtin.profile.threads != builtin.Threads.None

fn work() {
	print("work")
}

fn main() {
	if TASKS {
		let _ := task.spawn(work).join()
	} else {
		work()
	}
	// work
	print(builtin.profile.io == builtin.Io.Blocking)   // true
}
```

## Bare metal {#profiles.bare}

Four things exist for bare-metal work, though they compile in any
profile:

- a top-level `let`: a global;
- `-> never`: a function that does not return (the type `panic` has);
- `@section(name, v)`: puts a value in a named linker section;
- `export const`: keeps the symbol in the binary.

`mete test` of a bare package runs its tests on this machine, with `app`
([testing](testing.md#testing.bare)).

### Globals {#profiles.globals}

A top-level `let` is a global. It is initialized at compile time and the
binding cannot be reassigned; only types built for sharing
(`atomic.Atomic`, see [atomics](#lowlevel.atomic)) change inside.

```mete
const atomic := @import("std").atomic

let ticks := atomic.Atomic[u32].new(0)

fn on_tick() {
	ticks.add(1)
}

fn stop(msg: str) -> never {
	panic(msg)
}

fn main() {
	on_tick()
	on_tick()
	print(ticks.load())                 // 2
	if ticks.load() == 0 {
		stop("no ticks")
	}
}
```

### Firmware {#profiles.firmware}

`blink.mete` is firmware for an STM32F4 board, profile `stm32` (based on
`bare`): no OS, no default allocator, no threads, no std I/O. It blinks
an LED from a timer interrupt and sends a CRC over the UART.
`mete build --bin blink` writes `blink.elf` / `blink.bin`, ready to
flash. It needs the `stm32` target, so it is only parsed here.

- `std.bare` has the vector table and start-up helpers, `std.mmio`
  hardware registers: `mmio.Reg[T].at(addr)` reads and writes an address
  with volatile access, so the compiler never removes or reorders them.
- The CPU reads the vector table at address 0 on reset. `@section` puts
  it where the linker script expects it; `export` keeps the symbol.
- An `extern fn` has the C calling convention, so the CPU can call it
  directly as an interrupt handler.
- With `heap = "manual"`, allocation is allowed only after the program
  sets `context.allocator`, here a fixed 4 KiB buffer.
- With `panic = "handler"`, the entry file must provide
  `pub fn on_panic(msg: str) -> never`. Declared as `pub fn
  on_panic(msg: str, at: str) -> never`, it also gets where the panic
  happened: `at` is `file:line:column`, as a trace prints it (empty
  where the runtime has none).

```mete {.fragment}
const bare := @import("std").bare
const mmio := @import("std").mmio
const atomic := @import("std").atomic
const mem := @import("std").mem
const crc := @import("crc.mete")            // the same file the desktop tool uses

const GPIOA_ODR := mmio.Reg[u32].at(0x4002_0014)   // pin outputs
const USART2_SR := mmio.Reg[u32].at(0x4000_4400)   // UART status
const USART2_DR := mmio.Reg[u32].at(0x4000_4404)   // UART data
const LED_PIN: u32 = 5                             // PA5: the board's LED

let ticks := atomic.Atomic[u32].new(0)

export const VECTORS := @section(".vectors", bare.CortexM.VectorTable{
	stack_top: bare.STACK_TOP,                // from the linker script
	reset: reset,
	systick: on_systick,
})

extern fn reset() -> never {
	bare.init_memory()                        // copy .data, zero .bss
	let mut pool: [4096]u8
	let mut fixed := mem.FixedBuffer.new(pool)
	context.allocator = fixed                 // heap = "manual": now allocation works
	bare.CortexM.systick_start(hz: 16_000_000, every_ms: 500)
	send_byte(crc.crc32("hello from mete".bytes()) as u8)
	while true {
		bare.CortexM.wait_for_interrupt()     // sleep until the next tick
	}
}

extern fn on_systick() {
	ticks.add(1)
	GPIOA_ODR.write(GPIOA_ODR.read() ^ (1 << LED_PIN))   // toggle the LED
}

fn send_byte(b: u8) {
	while USART2_SR.read() & (1 << 7) == 0 {}            // wait: TX empty
	USART2_DR.write(b as u32)
}

pub fn on_panic(msg: str) -> never {
	for b in msg.bytes() {
		send_byte(b)
	}
	while true {
		GPIOA_ODR.write(GPIOA_ODR.read() | (1 << LED_PIN))  // LED stays on: crashed
	}
}
```

The linker script (`stm32f4.ld`) says where flash and RAM are, puts
`.vectors` first in flash, and defines the symbols `std.bare` uses:
`_stack_top` (`bare.STACK_TOP`) and the bounds of `.data` and `.bss`
(`bare.init_memory()`).

### What a profile forbids {#profiles.errors}

Using what the profile lacks is a compile error at the line of the use.
It names the profile setting and the line, also for lines inside
libraries: "std.fmt.Builder.write (fmt.mete:LINE) allocates, called from
blink.mete:LINE". In the `stm32` profile above:

| Code | Error |
|---|---|
| `fs.read_bytes("x")` | `std.fs` needs io = blocking \| event; profile `stm32` has io = none |
| `task.spawn(fn() { ... })` | `std.task.spawn` needs threads = os \| green; profile `stm32` has threads = none |
| `print("tick")` | `print` needs io; profile `stm32` has io = none (hint: write to the UART) |
| `[..][1, 2, 3]` before `context.allocator` is set | heap = manual: no allocator in `context` here; set `context.allocator` first |

These need the `stm32` profile, which a page's blocks do not have, so
they are not checked here.

Only code the program can run is checked against the profile: a
function nothing calls (from `main`, an `export fn`, a value made of
it) is given no code, so what it would need is never needed. A helper
that only `test` blocks call can allocate in a program with no heap:
`mete test` builds it [on this machine](testing.md#testing.bare). The
other checks still see it: a type error in it is an error.

## Dev and release {#profiles.dev}

`--dev` / `--release` is separate from the profile. In `bare` with
`--dev`, the `?` probe writes through `on_probe(text)` if the entry file
has one (to the UART, for example), and is removed otherwise.

## Edge cases {#profiles.edges}

- A profile is chosen for a program, not for a file: one source may be built
  for several, and `if` on `@import("builtin")` picks between them while
  compiling. The part not picked is still checked for names, not for what
  the profile lacks.
- `--profile` on the command line wins over `[[bin]] profile`, and that over
  `[package] profile`.
- A test is run on this machine, so `mete test` of a `bare` project runs what
  needs no device ([tests of firmware](#testing.bare)).
