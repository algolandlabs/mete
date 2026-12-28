# std.stats {#std-stats}

`std.stats` is statistics over a slice of floats: averages and spread,
the relation of two series, and the usual distributions. `mete doc
std.stats` lists every item.

```mete
const stats := @import("std").stats

fn main() {
	let xs := [2.0, 4.0, 4.0, 4.0, 5.0, 5.0, 7.0, 9.0]
	print(stats.mean(xs[..]))                   // 5.0
	print(stats.median(xs[..]))                 // 4.5
	print(stats.pstddev(xs[..]))                // 2.0
	print(stats.quantile(xs[..], 0.9))          // 7.6
	print(stats.max(xs[..]))                    // 9.0
}
```

The items are `f32` or `f64`. Whole numbers are converted first; the data
does not have to be sorted, and is not changed.

```mete
const stats := @import("std").stats

fn main() {
	let ages := [31, 25, 40]
	let mut xs: [..]f64
	for a in ages {
		xs.append(a as f64)
	}
	print(stats.mean(xs))                       // 32.0
	// print(stats.mean(ages[..]))              // ERROR: `i64` is not `Float`
}
```

## Which deviation {#std-stats.spread}

| The data is | Variance | Standard deviation |
|---|---|---|
| a sample of something larger (divides by n - 1) | `stats.variance` | `stats.stddev` |
| all there is (divides by n) | `stats.pvariance` | `stats.pstddev` |

When in doubt it is the sample: `stats.stddev`.

## Two series {#std-stats.two}

```mete
const stats := @import("std").stats

fn main() {
	let hours := [1.0, 2.0, 3.0]
	let marks := [2.0, 4.0, 6.0]
	print(stats.correlation(hours[..], marks[..]))  // 1.0
	let line := stats.linreg(hours[..], marks[..])
	print(line.slope)                           // 2.0
	print(line.intercept)                       // 0.0
	print(line.r2)                              // 1.0
	print(line.predict(4.0))                    // 8.0
}
```

`stats.linreg` is the least-squares line `y = slope * x + intercept`;
`r2` is how much of the spread of `y` it explains, 0 to 1.

## Distributions {#std-stats.dist}

A distribution has its density (`_pdf`, for counts `_pmf`), the
probability of a value up to `x` (`_cdf`) and the value with a given
probability below it (`_quantile`).

| Distribution | Calls | Parameters |
|---|---|---|
| normal | `normal_pdf`, `normal_cdf`, `normal_quantile` | `mean: 0.0`, `sd: 1.0` |
| Student's t | `t_pdf`, `t_cdf`, `t_quantile` | degrees of freedom |
| χ² | `chi2_pdf`, `chi2_cdf`, `chi2_quantile` | degrees of freedom |
| F | `f_pdf`, `f_cdf`, `f_quantile` | two degrees of freedom |
| binomial | `binomial_pmf`, `binomial_cdf`, `binomial_quantile` | trials, chance |
| Poisson | `poisson_pmf`, `poisson_cdf`, `poisson_quantile` | the expected count |

A 95 % interval for a mean, from a small sample:

```mete
const std := @import("std")
const stats := std.stats
const math := std.math

fn main() {
	let xs := [5.1, 4.9, 5.3, 5.0, 5.2]
	let n := len(xs) as f64
	let mean := stats.mean(xs[..])
	let t := stats.t_quantile(0.975, n - 1.0)
	let half := t * stats.stddev(xs[..]) / math.sqrt(n)
	print("{mean:.2} ± {half:.2}")              // 5.10 ± 0.20
	print("{stats.normal_cdf(1.96):.4}")        // 0.9750
	print("{stats.normal_quantile(0.975):.4}")  // 1.9600
	print("{stats.binomial_pmf(5.0, 10.0, 0.5):.4}")    // 0.2461
}
```

Counts are floats here too: `binomial_pmf(5.0, 10.0, 0.5)`.

## Edge cases {#std-stats.edges}

| Case | What happens |
|---|---|
| an empty slice | `stats.sum` gives 0.0; the rest panic: they ask for at least one item |
| `stats.variance`, `stats.stddev` of one item | panic: at least two; `pvariance` gives 0.0 |
| two series of different lengths | panic |
| `stats.correlation` with a series that is constant | `nan` |
| a `nan` among the items | the mean and the median are `nan`: take them out first |
| `stats.quantile(xs, q)` with `q` outside 0.0 to 1.0 | panic; between two items the value is on the line between them |
| `stats.sum([1e16, 1.0, -1e16])` | 1.0: the sum keeps what a plain loop loses |

The panics name the condition:

```mete
const stats := @import("std").stats

fn main() {
	let empty: [..]f64 = []
	print(stats.sum(empty))                     // 0.0
	print(stats.sum([1e16, 1.0, -1e16][..]))    // 1.0
	// print(stats.mean(empty))                 // PANIC: @requires(len(xs) >= 1)
}
```

## Not here {#std-stats.not}

| Looked for | Is |
|---|---|
| `statistics.stdev`, `np.std` | `stats.stddev`; `np.std` divides by n: `stats.pstddev` |
| `np.percentile(xs, 90)` | `stats.quantile(xs, 0.9)` |
| `statistics.mode`, a histogram, counting values | a `map[T]i64` and a loop |
| statistics along an axis of a matrix | `std.nd` |
| random numbers of a distribution | [std.rand](#std-rand): `rng.normal()` |
| drawing a chart | `std.plot` |
