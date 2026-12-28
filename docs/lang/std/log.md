# std.log {#std-log}

`std.log` writes what a program does, one line an event, each with a
level and named values. The lines go to standard error, so they do not mix
with the program's output. `mete doc std.log` lists every item.

```mete
const std := @import("std")
const log := std.log

fn main() {
	log.info("server started", attrs: [log.int("port", 8080)])
	log.debug("not shown: below the level")
	log.warn("slow request", attrs: [log.string("path", "/a"), log.duration("took", std.time.Duration.millis(1500))])
	log.err("cannot save", attrs: [log.string("file", "a b.txt")])
}
```

```text
time=2026-12-25T05:54:34.112903Z level=INFO msg="server started" port=8080
time=2026-12-25T05:54:34.112980Z level=WARN msg="slow request" path=/a took=1.5s
time=2026-12-25T05:54:34.112993Z level=ERROR msg="cannot save" file="a b.txt"
```

The message is a fixed text; what changes from event to event goes into
`attrs`. Then the lines can be searched and counted by their values.
`error` is a word of the language, so that level's call is `log.err`.

## Levels {#std-log.levels}

`Debug`, `Info`, `Warn`, `Error`; the default logger writes `Info` and
above. Whoever runs the program chooses, without building it again:

| Environment | Does |
|---|---|
| `METE_LOG=debug` | the lowest level written: `debug`, `info`, `warn`, `error` |
| `METE_LOG_FORMAT=json` | the form: `text`, `json`, `pretty` |
| `METE_LOG_TIME=off` | no time in the lines, for a system that adds its own |

In the program: `log.set_level(log.Level.Debug)`,
`log.set_format(log.Format.Pretty)`; these win over the environment.
`log.enabled(log.Level.Debug)` says whether a line would be written: ask
it before work that only the line needs.

## Values {#std-log.attrs}

| Call | Value |
|---|---|
| `log.string(key, s)`, `log.int(key, n)`, `log.float(key, x)`, `log.bool(key, b)` | that type |
| `log.duration(key, d)`, `log.moment(key, t)` | a `time.Duration`, a `time.Time` |
| `log.cause(e)` | an error, under the key `error` |
| `log.any(key, v)` | anything that can be printed, as its text |
| `log.group(key, attrs)` | several under one name: `req.id=7`; an object in JSON |

## A logger of one's own {#std-log.logger}

The default logger writes to standard error only. A `log.Logger` is made
from a handler (where the lines go and in what form) and a level; it is a
value, passed to what needs it. `with` gives a logger that adds the same
attributes to each line, `with_group` one that puts what follows under a
name.

```mete
const log := @import("std").log

fn handle(logger: log.Logger, status: i64) {
	logger.info("handled", attrs: [log.int("status", status)])
}

fn main() {
	let kept := log.Captured.new()
	let logger := log.Logger.new(kept.handler(false), log.Level.Info).without_time()
	handle(logger.with([log.string("request_id", "a1")]), 200)
	handle(logger.with_group("http"), 404)
	logger.debug("below the level")
	for line in kept.lines() {
		print(line)
	}
}
```

```text
level=INFO msg=handled request_id=a1 status=200
level=INFO msg=handled http.status=404
```

| Handler | Lines |
|---|---|
| `log.text(w)` | `key=value`, to any writer |
| `log.json_lines(w)` | a JSON object a line, for a program that collects them |
| `log.pretty(w, color)` | short, for a person at a terminal |
| `log.multi([a, b])` | to each of several |
| `log.filter(level, h)` | only `level` and above go on to `h` |
| `log.sampled(100, h)` | the first and every 100th; errors always |
| `log.discard()` | none |
| `log.Captured.new().handler(as_json)` | kept in memory, for a test |
| `fn(r: log.Record) { … }` | your own: a handler is a function |

To a file and to the terminal at once, with different levels:

```mete
const std := @import("std")
const log := std.log
const io := std.io

fn main() -> ! {
	let path := "{std.testing.tmp()}/app.log"
	{
		let file := try std.fs.create(path)
		let logger := log.Logger.new(log.multi([
			log.json_lines(file),
			log.filter(log.Level.Error, log.text(io.stderr())),
		]), log.Level.Debug).without_time()
		logger.debug("loaded", attrs: [log.int("items", 3)])
	}
	print((try std.fs.read_string(path)).trim())    // {"level":"DEBUG","msg":"loaded","items":3}
}
```

## How long something took {#std-log.timer}

`let t := log.timer("load")` starts a clock; `t.done()` writes the line
`msg=load elapsed=1.5s` at `Info`. `t.done(attrs: […])` adds values.

## Edge cases {#std-log.edges}

| Case | What happens |
|---|---|
| a value with spaces, quotes or line breaks | in quotes, escaped: one event is always one line |
| a level below the logger's | nothing is written; the `attrs` array is still made: ask `enabled` first where that costs |
| `METE_LOG` with a word that is no level | as if it were not set: `Info` |
| a duration in JSON | nanoseconds, a number: `1500000000` |
| several tasks writing at once | whole lines, never mixed |
| the handler's writer fails (a full disk) | the line is lost, the program goes on |
| standard error is not a terminal | `pretty` writes without colours |

## Not here {#std-log.not}

| Looked for | Is |
|---|---|
| `log.info("port {}", port)`, a message with the values in it | `log.info("started", attrs: [log.int("port", port)])` |
| `log.Fatal`, `logging.critical` | `log.err(…)`, then `std.os.exit(1)` |
| `log.error` | `log.err` |
| `slog.With`, a child logger | `logger.with([…])` |
| a logger per module, a tree of loggers | a `Logger` value passed on, with an attribute for the module |
| files that are renamed by size or day | not in std: write to standard error and let the system keep it |
| the program's own output | `print`, `std.io.stdout()` |
| looking at a value while working on a program | `x ?` in a `--dev` build |
