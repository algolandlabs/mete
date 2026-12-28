# Dates and time {#howto-time}

```mete
const time := @import("std").time

fn main() -> ! {
	let now := time.Time.now()
	print(now.local().strftime("%d.%m.%Y %H:%M") != "")      // true

	let deadline := try time.Date.parse("2026-12-31")
	let today := try time.Date.parse("2026-12-25")
	print("{deadline.days_since(today)} kun qoldi")     // 6 kun qoldi

	let start := time.Instant.now()
	time.sleep(time.Duration.millis(10))
	print(start.elapsed() >= time.Duration.millis(10))  // true
}
```

`Instant` to measure, `Time` for a moment, `Date` for a day. More:
[std.time](#std-time).
