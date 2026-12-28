# Tutorial: decisions and loops {#tutorial-control}

## if {#tutorial-control.if}

```mete
fn main() {
	let spent := 85_000
	let limit := 100_000
	if spent > limit {
		print("too much")
	} else if spent > limit / 2 {
		print("careful")                        // careful
	} else {
		print("fine")
	}
}
```

No brackets around the condition, and always braces around what follows. The
condition is a `bool`: `if spent` is an error, write `spent != 0`. Join two
with `and`, `or`, `not`.

An `if` can also give a value:

```mete
fn main() {
	let n := 1
	let word := if n == 1 { "thing" } else { "things" }
	print("{n} {word}")                         // 1 thing
}
```

## for {#tutorial-control.for}

`for` walks over something: here the numbers from 1 to 3, as `1..4` stops
before 4.

```mete
fn main() {
	let mut total := 0
	for day in 1..4 {
		total += day * 1000
		print("day {day}: {total}")             // day 3: 6000
	}
}
```

## while {#tutorial-control.while}

`while` goes on as long as its condition is true:

```mete
fn main() {
	let mut saved := 0
	let mut weeks := 0
	while saved < 1_000_000 {
		saved += 150_000
		weeks += 1
	}
	print(weeks)                                // 7
}
```

`break` leaves a loop, `continue` goes to its next turn.

## match {#tutorial-control.match}

Many cases of one value:

```mete
fn main() {
	let day := 6
	let kind := match day {
		1..6 => "work"
		6, 7 => "rest"
		_ => "no such day"
	}
	print(kind)                                 // rest
}
```

`_` is everything else. A `match` that forgets a case does not compile.

## Try it {#tutorial-control.try}

Print the numbers from 1 to 20, but `fizz` for those that 3 divides, `buzz`
for 5, and `fizzbuzz` for both.

Next: [functions](#tutorial-functions). The rules in full:
[control flow](#control).
