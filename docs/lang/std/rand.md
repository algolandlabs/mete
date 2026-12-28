# std.rand {#std-rand}

`std.rand` makes pseudo-random numbers: dice, samples, shuffles, test
data. There is no hidden global generator: a program makes a `rand.Rng`
and passes it on. For passwords, tokens and keys use `std.crypto.random`,
never this package. `mete doc std.rand` lists every item.

```mete
const rand := @import("std").rand

fn main() {
	let mut rng := rand.Rng.from_entropy()
	let dice := rng.int(1, 7)
	print(dice >= 1 and dice <= 6)              // true
}
```

The upper end is not included, as in a range: a die is `int(1, 7)`.

## Seeding {#std-rand.seed}

| Call | Numbers |
|---|---|
| `rand.Rng.from_entropy()` | different on every run |
| `rand.Rng.new(seed)` | the same for the same seed, on every run and every machine |

A test or a simulation that has to be repeated uses a seed. The generator
changes with every number, so it is `let mut`, and a function that draws
from it takes `rng: mut rand.Rng`.

```mete
const rand := @import("std").rand

fn roll(rng: mut rand.Rng, times: i64) -> i64 {
	let mut sum := 0
	for _ in 0..times {
		sum += rng.int(1, 7)
	}
	sum
}

fn main() {
	let mut a := rand.Rng.new(7)
	let mut b := rand.Rng.new(7)
	print(roll(a, 10) == roll(b, 10))           // true
	let mut c := rand.Rng.new(7)
	print(c.int(1, 7))                          // 5
}
```

## What can be drawn {#std-rand.draw}

| Call | Gives |
|---|---|
| `rng.int(lo, hi)` | an `i64` in `lo..hi`, every one equally likely |
| `rng.float()` | an `f64` from 0.0 up to, not including, 1.0 |
| `rng.uniform(lo, hi)` | an `f64` from `lo` up to `hi` |
| `rng.bool()` | `true` or `false` |
| `rng.normal()` | the bell curve: mean 0, deviation 1; `mean:` and `stddev:` set others |
| `rng.u64()` | 64 random bits |
| `rand.choice(rng, xs)` | one item of a slice |
| `rand.shuffle(rng, xs)` | puts the slice's items in a random order, in place |
| `rand.permutation(rng, n)` | the numbers `0..n` in a random order |

```mete
const rand := @import("std").rand

fn main() {
	let mut rng := rand.Rng.new(7)
	let mut cards := [1, 2, 3, 4, 5]
	rand.shuffle(rng, cards[..])
	print(cards)                                // [1, 5, 3, 2, 4]
	let names := ["Ali", "Vali", "Gani"]
	print(rand.choice(rng, names[..]) in names) // true

	// A chance of 30 %.
	let mut hits := 0
	for _ in 0..10000 {
		if rng.float() < 0.3 {
			hits += 1
		}
	}
	print(hits > 2800 and hits < 3200)          // true

	// Three different items out of five: the first of a permutation.
	let picks := rand.permutation(rng, 5)
	print(len(picks[..3]))                      // 3
}
```

`shuffle` is for items that copy. Items that move (arrays, maps) cannot
be taken out of a slice: draw a `permutation` and use it as indexes.

## Several tasks {#std-rand.tasks}

A `Rng` belongs to one task. Give each its own, from one seed, with
`jump`: it moves a copy so far on that the two never give the same run of
numbers.

```mete
const rand := @import("std").rand

fn main() {
	let mut a := rand.Rng.new(7)
	let mut b := a
	b.jump()
	print(a.u64() == b.u64())                   // false
}
```

Without the `jump` a copy gives the same numbers as the original.

## Edge cases {#std-rand.edges}

| Case | What happens |
|---|---|
| `rng.int(5, 5)`, `lo` not below `hi` | panic: `rand: int(5, 5) needs lo < hi` |
| `rand.choice` of an empty slice | panic |
| `rand.shuffle` of nothing or one item | nothing |
| `let rng := ...` without `mut`, then `rng.int(..)` | an error: the generator changes |
| `let b := a` of a `Rng` | a copy with the same state: both give the same numbers |
| `rand.Rng.new(0)` | a seed like any other |

```mete
const rand := @import("std").rand

fn main() {
	let mut rng := rand.Rng.new(1)
	print(rng.int(-3, -2))                      // -3
	// rng.int(5, 5)                            // PANIC: needs lo < hi
}
```

## Not here {#std-rand.not}

| Looked for | Is |
|---|---|
| `random.randint(1, 6)`, both ends included | `rng.int(1, 7)` |
| `random.random()`, `rand.Float64()`, `Math.random()` | `rng.float()` |
| `rand()`, `rand::thread_rng()`, a global generator | not in Mete: make one in `main`, pass it on |
| `random.seed(7)`, `srand` | `rand.Rng.new(7)` |
| `random.sample(xs, k)` | `rand.permutation(rng, len(xs))[..k]` as indexes |
| `random.gauss` | `rng.normal(mean: 10.0, stddev: 2.0)` |
| a password, a token, a key, a salt | `std.crypto.random` |
| a UUID | `std.uuid` |
| an array of random numbers | a loop, or `std.nd` for arrays of any shape |
