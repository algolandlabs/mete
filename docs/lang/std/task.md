# std.task {#std-task}

`std.task` is tasks and what they share: channels, locks, groups. `mete
doc std.task` lists every item; [concurrency](#concurrency) explains them.

```mete
const task := @import("std").task

fn main() -> ! {
	let handle := task.spawn(fn() -> i64 { 6 * 7 })
	print(try handle.join())                    // 42

	let ch := task.Channel[i64].new(capacity: 4)
	task.spawn(fn() {
		for i in 0..3 {
			ch.send(i)
		}
		ch.close()
	})
	let mut sum := 0
	for x in ch {
		sum += x
	}
	print(sum)                                  // 3
}
```

| You want | Take |
|---|---|
| something done beside, and its result | `spawn`, `handle.join()` |
| several, over variables of this function | `scope` |
| values from one task to another | `Channel` |
| the first of several channels, or a time limit | `select`, `recv_timeout` |
| one value many tasks change | `Shared[Mutex[T]]`, `Shared[RwLock[T]]`, `Atomic[T]` |
| no more than n at once | `Semaphore` |
| to wait for tasks started in several places | `WaitGroup` |
| a value made once, by whoever is first | `OnceCell` |
| to survive a panic | `catch`, or the `TaskError.Panicked(msg)` of `join` |
| a call into C that blocks for long | `blocking` |
| the same work on every item of an array | [std.par](#std-par) |

## Several at a time {#std-task.workers}

A channel of jobs, some workers, and a channel of results. The one who sends
closes the jobs; each worker ends when they run out.

```mete
const std := @import("std")
const task := std.task

fn main() {
	let jobs := task.Channel[i64].new(capacity: 10)
	let results := task.Channel[i64].new(capacity: 10)

	// A list of handles begins with the first one, or is empty with a type.
	let mut workers: [..]task.Handle[i64] = []
	for _ in 0..3 {
		workers.append(task.spawn(fn() -> i64 {
			let mut done := 0
			for n in jobs {                     // until `jobs` is closed
				results.send(n * n)
				done += 1
			}
			done
		}))
	}
	let sender := task.spawn(fn() {
		for n in 1..101 {
			jobs.send(n)
		}
		jobs.close()
	})

	let mut sum := 0
	let start := std.time.Instant.now()
	for _ in 0..100 {
		let left := 2_000_000_000 - start.elapsed().as_nanos()
		let r := results.recv_timeout(left) else {
			print("the time is up")
			break
		}
		sum += r
	}
	print(sum)                                  // 338350

	// One by one, so that each worker's panic is told.
	let mut done := 0
	while len(workers) > 0 {
		match workers.pop().join() {
			ok(n) => done += n
			err(e) => print("a worker failed: {e}")
		}
	}
	print(done)                                 // 100
	sender.join() else |e| print("the sender failed: {e}")
}
```

- A task without a result gives a `Handle` whose type has no name to write.
  Let the list take it from its first item, `let mut hs := [..][task.spawn(…)]`,
  or let the task give something, as above.
- `join_all(handles)` is shorter; of several panics it gives the first.

## Stopping tasks {#std-task.stop}

`close` on a channel is seen by everyone who looks at it, however many they
are: a `select` on it is ready, a `for` over it ends.

```mete
const std := @import("std")
const task := std.task

fn main() {
	let stop := task.Channel[bool].new(capacity: 1)
	let ticker := task.spawn(fn() -> i64 {
		let mut turns := 0
		// Ready (0) when `stop` is closed; -1 when 5 ms passed.
		while task.select([stop.ready()], timeout_ns: 5_000_000) == -1 {
			turns += 1
		}
		turns
	})
	std.time.sleep(std.time.Duration.millis(60))
	stop.close()
	let turns := ticker.join() else -1
	print(turns > 0)                            // true
}
```

`recv_timeout` and `try_recv` give `none` for "nothing yet" and for "closed"
alike. Who must tell them apart waits with `select`: it gives -1 only when the
time passed.

## Edge cases {#std-task.edges}

| Case | What happens |
|---|---|
| the end of `main` | ends the program; tasks that still run are cut off: `join` them |
| a panic in a task | ends that task; `join` gives `TaskError.Panicked` |
| a `Channel` made with no capacity | `send` waits until somebody takes the value |
| `recv` on a closed channel | what is left in it, then `none` |
| tasks that wait for each other, `recv` with nobody left to send | wait for ever, and nothing says so: `close` a channel when its sender is done |
| cancelling a task | cannot be done from outside: give it a channel to look at, or an `Atomic[i64]` that is 0 or 1 ([stopping](#std-task.stop)) |

## Not here {#std-task.not}

| Looked for | Is |
|---|---|
| `async`, `await`, `Promise` | plain calls that wait; `spawn` and `join` to do two at once |
| `go f()` | `task.spawn(fn() { f() })` |
| `Arc<Mutex<T>>`, `sync.Mutex` | `task.Shared[task.Mutex[T]]` |
| a thread pool | tasks have one; `Semaphore` limits how many run |
| `time.after`, tickers, timeouts | [std.time](#std-time.timers) |
