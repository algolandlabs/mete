# Tutorial: when something goes wrong {#tutorial-errors}

There is no `null` and there are no exceptions. A function that may have
nothing to give, or may fail, says so in its type, and the caller has to
decide what happens then.

## Maybe a value: ?T {#tutorial-errors.optional}

```mete
fn largest(xs: []i64) -> ?i64 {
	if len(xs) == 0 {
		return none
	}
	let mut best := xs[0]
	for x in xs {
		if x > best {
			best = x
		}
	}
	best
}

fn main() {
	print(largest([3, 9, 4]) else 0)            // 9
	if let x := largest([]) {
		print("the largest is {x}")
	} else {
		print("nothing yet")                    // nothing yet
	}
}
```

`else` gives a value for the case that there is none. `if let` has the value in
its first branch only.

## A value or an error: E!T {#tutorial-errors.error}

When the caller should know why, name the reasons:

```mete
error BadLine {
	NoSum
	NotANumber(text: str)
}

fn sum_of(line: str) -> BadLine!i64 {
	let parts := line.split(";")
	if len(parts) < 2 {
		return BadLine.NoSum
	}
	parts[1].parse_int() else return BadLine.NotANumber(parts[1])
}

fn main() {
	for line in ["food;4500", "food", "food;many"] {
		match sum_of(line) {
			ok(sum) => print("sum {sum}")       // sum 4500
			NoSum => print("no sum")            // no sum
			NotANumber(text) => print("`{text}` is no number")  // `many` is no number
		}
	}
}
```

## Passing it on: try {#tutorial-errors.try}

Most functions do not know what to do about an error. `try` takes the value,
or leaves the function with the error:

```mete
error BadLine {
	NotANumber(text: str)
}

fn number(text: str) -> BadLine!i64 {
	text.parse_int() else return BadLine.NotANumber(text)
}

fn total(texts: []str) -> BadLine!i64 {
	let mut out := 0
	for t in texts {
		out += try number(t)
	}
	out
}

fn main() {
	print(total(["1", "2"]) else 0)             // 3
	let n := total(["1", "x"]) else |e| {
		print("stopped: {e}")                   // stopped: BadLine.NotANumber(text: "x")
		return
	}
	print(n)
}
```

A type `!i64` without a name before the `!` means: any error. `main` may be
`fn main() -> !`, and then `try` works in it as well: an error that comes
there is printed, and the program ends with status 1.

## Mistakes of the program itself {#tutorial-errors.panic}

An index past the end, a division by zero, `assert(false)`: these are mistakes
in the code, not something to handle. The program stops and says where. When
you meet one, repair the code.

## Try it {#tutorial-errors.try-it}

Write `fn parse(line: str) -> BadLine!Expense` for lines such as
`4500;food;bread`, where the note may be missing.

Next: [who a value belongs to](#tutorial-ownership). The rules in full:
[optionals and errors](#errors).
