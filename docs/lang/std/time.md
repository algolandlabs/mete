# std.time {#std-time}

`std.time` is lengths of time, dates, moments, time zones and timers. Each
of these has a type of its own, so a length is never taken for a moment
and a date without a zone never for a moment on the timeline. `mete doc
std.time` lists every item.

```mete
const time := @import("std").time

fn main() -> ! {
	let start := time.Instant.now()
	let day := try time.Date.parse("2026-01-31")
	print(day.add_months(1))                    // 2026-02-28
	print(day.weekday())                        // Saturday
	let t := try time.Time.parse_rfc3339("2026-11-03T09:30:00Z")
	print(t.in_zone(try time.Zone.named("Asia/Tashkent")))      // 2026-11-03T14:30:00+05:00
	print(start.elapsed() < time.Duration.secs(5))      // true
}
```

| Type | Is | Made by |
|---|---|---|
| `Duration` | a length: 90 seconds | `Duration.secs(90)`, `millis`, `mins`, `hours`, `Duration.parse("1m30s")` |
| `Instant` | a point of a clock that never goes back, to measure with | `Instant.now()` |
| `Time` | a moment, seen in a zone | `Time.now()`, `Time.from_unix(n)`, `Time.parse_rfc3339(s)` |
| `Date` | a day: 2026-11-03 | `time.today()`, `Date.new(y, m, d)`, `Date.parse(s)` |
| `TimeOfDay`, `DateTime` | a clock's reading, with no zone | `DateTime.parse(s)`, `DateTime.new(…)` |
| `Zone` | the rules of a place | `Zone.utc()`, `Zone.local()`, `Zone.named("Europe/Paris")`, `Zone.fixed_hm(5, 0)` |

## How long something takes {#std-time.measure}

`Instant`, not `Time`: the wall clock may be set back in the middle.

```mete
const time := @import("std").time

fn main() {
	let start := time.Instant.now()
	time.sleep(time.Duration.millis(20))
	let took := start.elapsed()
	print(took >= time.Duration.millis(20))     // true
	print(time.Duration.millis(1500))           // 1.5s
	print(time.Duration.secs(90) * 2)           // 3m0s
	print(time.Duration.secs(90).as_mins())     // 1
	print(time.Duration.millis(1500).as_secs_f64())     // 1.5
}
```

Durations add, subtract, compare, and multiply by a whole number;
`d.scale(1.5)` takes a fraction. `as_secs()` and its like cut the rest
off. `time.Stopwatch` pauses and counts laps. To compare two ways of
doing a thing, write a benchmark: `mete bench`.

## Dates {#std-time.dates}

```mete
const time := @import("std").time

fn main() -> ! {
	let a := try time.Date.parse("2026-01-31")
	let b := try time.Date.parse("2026-12-25")
	print(b.days_since(a))                      // 328
	print(a.add_days(1))                        // 2026-02-01
	print(a < b)                                // true
	print("{a.year()} {a.month()} {a.day()}")   // 2026 1 31
	print(a.last_of_month().day())              // 31
	print(b.start_of_week(time.Weekday.Monday))     // 2026-12-21
}
```

A month later than January 31 is the last day of February: a day the
month does not have becomes its last one. So adding a month twice is not
always adding two; count from the first date.

## Moments and zones {#std-time.moments}

Keep moments as `Time` (or its `unix()` number), and turn them into a
zone only to show them. A `DateTime` is what a clock on the wall says;
`dt.in_zone(zone)` tells which moment that is.

```mete
const time := @import("std").time

fn main() -> ! {
	let paris := try time.Zone.named("Europe/Paris")
	let t := try time.Time.new(2026, 7, 14, 21, 0, 0, paris)
	print(t.utc())                              // 2026-07-14T19:00:00Z
	print(t.unix())                             // 1784055600
	print(t.offset())                           // 7200
	print(t.add(time.Duration.hours(3)).date()) // 2026-07-15
	print(t.start_of_day())                     // 2026-07-14T00:00:00+02:00
	print(t == t.utc())                         // true
}
```

`t.add(Duration.days(1))` is 24 hours later; `t.add_days(1)` is the same
time on the next day, also when the clocks change in between.

## Reading and writing {#std-time.format}

| Form | Read | Written |
|---|---|---|
| `2026-11-03T09:30:00Z` (RFC 3339, JSON, logs) | `Time.parse_rfc3339(s)` | `"{t}"`, `t.rfc3339()` |
| `Tue, 03 Nov 2026 09:30:00 GMT` (HTTP) | `Time.parse_http(s)` | `t.http()` |
| an email's date | `Time.parse_rfc2822(s)` | `t.rfc2822()` |
| any other | `Time.parse(s, layout, zone)`, `DateTime.parse_with(s, layout)` | `t.strftime(layout)` |

```mete
const time := @import("std").time

fn main() -> ! {
	let dt := try time.DateTime.parse_with("03.11.2026 14:05", "%d.%m.%Y %H:%M")
	print(dt)                                   // 2026-11-03T14:05:00
	print(dt.strftime("%A %-d %B, %I:%M %p"))   // Tuesday 3 November, 02:05 PM
}
```

| Field | Is | Field | Is |
|---|---|---|---|
| `%Y`, `%y` | 2026, 26 | `%H`, `%I`, `%p` | 00–23, 01–12, AM/PM |
| `%m`, `%B`, `%b` | 11, November, Nov | `%M`, `%S` | minute, second |
| `%d`, `%e` | 03, ` 3` | `%L`, `%f`, `%N` | 3, 6 or 9 digits of the second's fraction |
| `%A`, `%a`, `%u` | Tuesday, Tue, 2 | `%z`, `%:z`, `%Z` | +0500, +05:00, the zone's short name |
| `%j`, `%V` | day of the year, ISO week | `%s` | seconds since 1970 |
| `%F`, `%T`, `%R` | `%Y-%m-%d`, `%H:%M:%S`, `%H:%M` | `%%` | a `%` |

`-` after the `%` takes the zeros off (`%-d` is `3`).

## Timers {#std-time.timers}

```mete
const time := @import("std").time

fn main() {
	let mut n := 0
	for _ in time.Ticker.new(time.Duration.millis(5)) {
		n += 1
		if n == 3 {
			break
		}
	}
	print(n)                                    // 3
	let slow := time.timeout(time.Duration.millis(20), fn() -> i64 {
		time.sleep(time.Duration.millis(200))
		1
	})
	print(slow)                                 // none
}
```

`sleep` stops only the task it is in. `Ticker` counts from its start, so
the work in between does not make it late. `time.after(d)` is a channel
that gets one value, and `timer.ready()`, `ticker.ready()` are cases of
`task.select`. What `timeout` gave up on runs on to its end, unseen: a
task cannot be stopped from outside.

## Where zones come from {#std-time.zones}

`Zone.named` reads the zone files of the system (`$TZDIR`, else
`/usr/share/zoneinfo`; on Android its one file of all zones). `Zone.local` is what
`TZ` says, else the machine's.

## Errors {#std-time.errors}

| `time.TimeError` | When |
|---|---|
| `Parse(why)` | the text is not in the form asked for: `25/12/2026` to `Date.parse`, `90` with no unit to `Duration.parse` |
| `Invalid(what)` | a date that does not exist: `2026-02-30`, month 13 |
| `UnknownZone(name)` | no zone of that name, or a system without zone files |

`time.describe(e)` is a line for the user.

```mete
const time := @import("std").time

fn main() {
	print(time.Date.parse("2026-02-30"))        // TimeError.Invalid(what: "day 30 of February 2026")
	print(time.Duration.parse("90"))            // TimeError.Parse(why: "duration \"90\": a unit is missing")
	print(time.Duration.parse("1h30m"))         // 1h30m0s
}
```

## Edge cases {#std-time.edges}

| Case | What happens |
|---|---|
| a time the clocks skip (02:30 when they go from 2 to 3) | an hour later: 03:30 |
| a time that comes twice (01:30 when they go back) | the first of the two |
| February 29 and a year more | February 28 |
| `Duration.days(1)` | always 24 hours |
| a negative `sleep` | returns at once |
| `b.since(a)` with `a` later | a negative duration |
| two `Time`s in different zones | compared as moments |
| `Time.now()` twice | the second may be earlier, if the clock was set: measure with `Instant` |
| leap seconds | there are none, as in the system's clock |

## On Windows {#std-time.windows}

- Windows has no such files. A program that asks for a zone by name, or for
  the local one, carries the IANA database (217 KB); `$TZDIR` wins over it.
  When a country changes its rules, a program knows after it is built with a
  newer Mete.
- The machine's zone goes by the system's own rules, which Windows keeps up
  to date. Its short name is the usual one (`EST`), or the offset (`+05`)
  where there is none.

## Not here {#std-time.not}

| Looked for | Is |
|---|---|
| `time.time()` | `time.Time.now().unix()`; to measure, `Instant.now()` |
| `Date.now()` in milliseconds | `Time.now().unix_millis()` |
| `time.sleep(0.5)`, `sleep(500)` | `time.sleep(time.Duration.millis(500))` |
| `timedelta`, `chrono::Duration`, `time.Second * 5` | `Duration.secs(5)` |
| `setInterval`, `setTimeout` | a task with a `Ticker`; a task that sleeps |
| Go's `"2006-01-02"` layouts | `%Y-%m-%d` |
| month names in other languages | not in std: `Date.month()` and a table of yours |
| `sleep` in microcontrollers | [profiles](#profiles) |
