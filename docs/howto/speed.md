# Find what is slow {#howto-speed}

1. Build with `--release`. A `--dev` program is many times slower and says
   nothing about speed.
2. Measure the whole: `time ./build/app/release/salom`.
3. See where the time goes, with a profiler of the system:

```text
$ mete build --release --frame-pointers
$ sample salom 5                       # macOS, while it runs; or Instruments
$ perf record -g ./salom && perf report    # Linux
```

4. Put the slow function into a `bench` block, change it, and compare:
   `mete bench` shows the time and the allocations of one run.

| Usually it is | Do |
|---|---|
| many small allocations (`allocs/op`) | one `[..]T` used again; text built with one [`fmt.Builder`](#std-fmt) and not with `s = "{s}{x}"` in a loop |
| `clone()` in a loop | a view (`[]T`), `own` where the value is not needed after |
| reading or writing in small pieces | `io.buf_reader`, `io.buf_writer` |
| the same search in a list again and again | a `map` or a `Set` |
| one processor at work | [`std.par`](#std-par) over the items |
| checks of indexes in the hottest loop | `mete check --checks` lists them; [the checks left](#build-test.checks) |

More: [profiling](#build-test.profile), [benchmarks](#testing.bench).
