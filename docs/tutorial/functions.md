# Tutorial: functions {#tutorial-functions}

A function has a name, what it takes, and what it gives:

```mete
fn percent(part: i64, whole: i64) -> f64 {
	part as f64 * 100.0 / whole as f64
}

fn main() {
	print("{percent(30_000, 120_000):.1}")      // 25.0
}
```

The types of the parameters are always written. The last expression is the
result, without `return`. `return` is for leaving early:

```mete
fn percent(part: i64, whole: i64) -> f64 {
	if whole == 0 {
		return 0.0
	}
	part as f64 * 100.0 / whole as f64
}

fn main() {
	print(percent(5, 0))                        // 0.0
}
```

A function without `->` gives nothing: it only does something.

## Values that are most often the same {#tutorial-functions.defaults}

A parameter with `=` may be left out. When it is given, it is given by its
name, so that a call says what it means:

```mete
fn money(sum: i64, unit: str = "so'm") -> str {
	"{sum} {unit}"
}

fn main() {
	print(money(5000))                          // 5000 so'm
	print(money(12, unit: "$"))                 // 12 $
}
```

## Two results {#tutorial-functions.two}

```mete
fn split_bill(sum: i64, people: i64) -> (i64, i64) {
	(sum / people, sum % people)
}

fn main() {
	let each, rest := split_bill(100_000, 3)
	print("{each} each, {rest} left")           // 33333 each, 1 left
}
```

## Changing what the caller has {#tutorial-functions.mut}

A function only reads its parameters. One that changes a variable of the
caller says `mut`:

```mete
fn add_tax(sum: mut i64) {
	sum += sum * 12 / 100
}

fn main() {
	let mut price := 50_000
	add_tax(price)
	print(price)                                // 56000
}
```

## Try it {#tutorial-functions.try}

Write `fn days_to_save(goal: i64, a_day: i64) -> i64`. How many days does
1 000 000 take with 70 000 a day? What should it do when `a_day` is 0?

Next: [text](#tutorial-text). The rules in full: [functions](#functions).
