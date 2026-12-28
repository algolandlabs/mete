# Find a crash or a leak {#howto-crash}

A panic names the place and what was wrong there:

```text
panic: index 12 is out of bounds for 10 items
  at main.mete:7:37
```

`mete explain 'index 12 is out of bounds'` tells what such a message
means and what usually causes it. The place is where it happened; the cause is often in the caller. Then:

- `x ?` after any expression prints it with its place, in a `--dev` build
  only, and gives the value on: `let n := count(xs) ?`.
- An error that leaves `main` prints the way it came, a line a `try`.
- A debugger: `lldb build/app/dev/salom`, `b main.mete:7`, `run`, `bt`,
  `p i` ([debugging](#build-test.debug)).

| Message | Usually |
|---|---|
| `index … is out of bounds` | `<=` for `<`, an empty list, an item removed in the loop: `xs.get(i)` gives an optional |
| `overflow` | a product or a sum too large for its type: `i64`, or `math.wrapping_add` where going round is meant |
| a crash with no panic (`segmentation fault`) | raw pointers or C: `mete build --sanitize` checks the C of the project |

## Memory that grows {#howto-crash.leak}

Mete frees values by itself, so memory that grows is most often held: a
list or a map that only gets longer. `mete run --report-alloc` prints at
the end how much was allocated, the most at one time, and what was not
given back. What C allocated and what is behind raw pointers is yours to
free ([memory](#memory.pointers)).

```mete
const mem := @import("std").mem

struct Cache {
	items: [..]str
}

fn main() {
	let mut c := Cache{items: ["a", "b"]}
	mem.drop(mem.take(c.items))                 // its memory is given back now
	print(len(c.items))                         // 0
}
```
