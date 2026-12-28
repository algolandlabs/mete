# Control flow {#control}

Level: beginner. Read first: [variables](#variables), [operators](#operators).

| Syntax | Meaning |
|---|---|
| `if c { } else { }` | choose a branch; also an expression |
| `while c { }` | repeat while a condition holds |
| `for x in r { }` | walk over every item of a range or a collection |
| `for init; cond; after { }` | every other loop |
| `break`, `continue` | leave the loop, go to the next iteration |
| `name: for …` | a label for `break name` / `continue name` |
| `match v { p => e }` | compare a value against patterns |
| `a..b` | a range: from `a`, up to but not including `b` |

There is no `do..while` and no separate infinite-loop keyword.

## if / else {#control.if}

The condition has no parentheses and must be `bool`. Braces are always
required.

`if` is also an expression; it replaces the ternary operator `c ? a : b`.
Used as a value, it needs an `else`, and both branches must have the same
type.

```mete
fn main() {
	let n := 7
	if n > 0 {
		print("positive")       // positive
	} else if n < 0 {
		print("negative")
	} else {
		print("zero")
	}

	let sign := if n < 0 { -1 } else { 1 }
	print(sign)                 // 1
	// let bad := if n > 0 { 1 }               // ERROR: missing `else`
	// let bad := if n > 0 { 1 } else { 1.0 }  // ERROR: i64 vs f64
}
```

## while {#control.while}

`while cond { }` repeats while the condition holds. An infinite loop is
`while true { }`, left with `break`.

```mete
fn main() {
	let mut i := 0
	while i < 5 {
		i += 1
	}
	print(i)                    // 5

	let mut tries := 0
	while true {
		tries += 1
		if tries == 3 {
			break
		}
	}
	print(tries)                // 3
}
```

## Ranges {#control.ranges}

`a..b` includes `a` and excludes `b`. There is only one range form.
Ranges work in `for … in` and in `match` patterns. They are values, so
they can be stored: `let r := 0..10`.

`..` binds looser than arithmetic: `1..n+1` means `1..(n+1)`.

## for … in {#control.for-in}

`for x in r { }` walks over every item of a range or a collection. The
bounds of a range are evaluated once, before the loop starts. The loop
variable is immutable and lives only in the loop body.

`for i, x in xs { }` gives the index too: of an array the item's number, of a
map the key, and of a `str` the **byte** where the character begins, so that
`s[i..len(s)]` starts at it: in `"éa"` the `a` is at 2.

```mete
fn main() {
	let n := 3
	for k in 0..3 {
		print(k)
	}
	// 0
	// 1
	// 2
	for k in 1..n+1 {
		print(k)
	}
	// 1
	// 2
	// 3
	let r := 0..4
	let mut sum := 0
	for k in r {
		sum += k
	}
	print(sum)                  // 6
	// for k in 0..5 { k = 10 }                // ERROR: `k` is immutable
}
```

An item that is a tuple is unpacked in the header: `for (a, b) in pairs { }`
and `for i, (a, b) in pairs { }` name its parts, as `let a, b := item`
would at the start of the body. Loops over arrays, slices and maps are
described with the collections ([arrays](types/arrays.md#arrays),
[maps](types/map.md#map)).

## for init; cond; after {#control.for-c}

The C-style header covers everything else: custom steps, counting down,
several variables. It is the one place where `name := value` declares
without `let`: the counter is mutable and lives only in the loop.

Each part is optional; the semicolons stay. `for ; j < 3; { }` is the
same as `while j < 3 { }`.

```mete
fn main() {
	for k := 0; k < 6; k += 2 {
		print(k)
	}
	// 0
	// 2
	// 4
	for k := 3; k > 0; k -= 1 {
		print(k)
	}
	// 3
	// 2
	// 1
	let mut j := 0
	for ; j < 3; {
		j += 1
	}
	print(j)                    // 3
}
```

An unsigned counter is never below zero, so `u >= 0` never ends the loop:

```mete
fn main() {
	// for u: u64 = 9; u >= 0; u -= 1 { }      // WARNING: condition is always true
}
```

## break and continue {#control.break}

`break` leaves the innermost loop; `continue` goes to its next iteration.

```mete
fn main() {
	for k in 0..100 {
		if k % 2 == 0 {
			continue
		}
		if k > 5 {
			break
		}
		print(k)
	}
	// 1
	// 3
	// 5
}
```

### Labels {#control.labels}

A label goes before `for` or `while` (`name: for …`) and is used only with
`break name` and `continue name`, to leave or continue an outer loop.

```mete
fn main() {
	outer: for row in 0..10 {
		for col in 0..10 {
			if row * col == 42 {
				print(row)              // 6
				break outer
			}
			if col > row {
				continue outer
			}
		}
	}
}
```

## match {#control.match}

`match` compares a value against patterns, top to bottom. The first match
wins. There is no fallthrough. A `match` must be exhaustive: `_` matches
everything else.

Patterns are kept small on purpose:

| Pattern | Example |
|---|---|
| literal | `0` |
| several values | `1, 2, 3` |
| range | `4..10` (4 to 9) |
| enum variant with bindings | `Shape.Circle(r)` |
| named constant | `SYS_WRITE`, `Sys.EXIT`, `limits.MAX` |
| anything | `_` |

Not supported: guards (`k if k < 0`), `@` bindings, nested destructuring.
Use `if` inside the arm instead.

A named constant stands for its value where a literal may be. It must be a
constant of the matched type whose value is known while checking types (a
literal one, as for `[N]T` lengths). A variable is not a pattern; compare
it with `if`.

```mete
const LIMIT: i64 = 7

fn main() {
	let n := 7
	match n {
		0 => print("zero")
		1, 2, 3 => print("small")
		4..10 => print("medium")    // medium
		_ => {
			print("large")
			print("really large")
		}
	}
	match n {
		LIMIT => print("at limit")  // at limit
		_ => print("other")
	}
}
```

### Arms {#control.match-arms}

An arm is an expression or a block. In a `match` used as a statement, an
arm may also be one assignment (`x = v`, `x += v`). In a `match` used as a
value, every arm must give a value.

```mete
fn main() {
	let n := 7
	let mut small := 0
	match n {
		0, 1, 2, 3 => small += 1
		_ => small = 0
	}
	print(small)                // 0

	let size := match n {
		0 => "zero"
		1..10 => "digit"
		_ => "number"
	}
	print(size)                 // digit
	// let wrong := match n { 0 => small += 1, _ => 0 }  // ERROR: an assignment gives no value for this `match`
	// let bad := match n { 0 => "zero" }      // ERROR: not exhaustive
}
```

## Probes in loops {#control.probe}

A `?` probe inside a loop prints on every iteration in `--dev`, with the
iteration number of the innermost loop: `#1 acc → 1 (i64)`, `#2 acc → 2
(i64)`, and so on.

## Edge cases {#control.edges}

```mete
fn main() {
	// No turn when the end is not after the start.
	for i in 5..2 { print(i) }
	for i in 0..0 { print(i) }
	let mut n := 3
	for i in 0..n {                     // the end is worked out once
		n = 0
		if i == 2 { print(i) }          // 2
	}
	for i := 10; i > 0; i -= 4 {        // down, by any step
		print(i)                        // 2
	}
	for ch in "ya" { print(ch) }        // a
	let m := {"b": 1, "a": 2}
	for k, v in m { print("{k}{v}") }   // a2
	let word := match 7 {
		0 => "zero"
		1..5 => "few"                   // 1 to 4
		5, 6, 7 => "some"
		_ => "many"
	}
	print(word)                         // some
	outer: for i in 0..3 {
		for j in 0..3 {
			if j == 1 { continue outer }
			if i == 2 { break outer }
			print("{i}{j}")             // 10
		}
	}
}
```

## Not here {#control.not}

| Looked for | In Mete |
|---|---|
| `loop`, `while (1)` | `while true { }` |
| `do { } while (c)` | `while true { …; if not c { break } }` |
| `while let Some(x) = it.next()` | `for x in it`, or `let x := it.next() else { break }` in `while true` |
| a step in a range (`0..10 by 2`), counting down | `for i := 0; i < 10; i += 2` |
| `break` with a value | a variable, or a function with `return` |
| guards in `match` (`n if n > 3`) | `if` in the arm, or an `if` chain |
| falling through to the next arm | several values in one arm: `1, 2 => …` |
| `goto` | labels on loops, `defer` |
| `try { } catch` | [errors are values](#errors) |
