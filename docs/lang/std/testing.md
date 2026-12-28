# std.testing {#std-testing}

Most of testing is in the language: `test "name" { }`, `assert`,
`mete test` ([tests](#testing)). `std.testing` holds what a test asks of
`mete test` itself: one call, a folder of its own.

```mete
const std := @import("std")

fn save(dir: str, text: str) -> std.io.IoError! {
	try std.fs.write_string("{dir}/note.txt", text)
}

test "a note is saved" {
	let dir := std.testing.tmp()
	try save(dir, "hi")
	assert((try std.fs.read_string("{dir}/note.txt")) == "hi")
}

fn main() {
	print(std.fs.is_dir(std.testing.tmp()))     // true
}
```

`testing.tmp()` is an empty folder, the same one for every call in a
test and another for every test, so tests that run at the same time do not
meet. `mete test` removes it when the test passes; when it fails the
folder stays, and the report names it.

## Edge cases {#std-testing.edges}

| Case | What happens |
|---|---|
| called outside `mete test` | a new temporary folder at each call, which stays: remove it with `fs.remove_all` |
| the folder cannot be made | a panic |
| a test that changes the working folder, an environment variable | seen by the other tests in the same program: pass paths instead |

## Not here {#std-testing.not}

| Looked for | Is |
|---|---|
| `assertEqual(a, b)`, `assert_eq!`, `expect(x).toBe(y)` | `assert(a == b)`: a failure shows both sides |
| comparing floats | `std.math.approx(a, b)` ([math](#std-math.approx)) |
| a test that expects a panic | `test "name" panics "part" { }` ([panics](#testing.panics)) |
| a test that expects an error | `assert(f() == MyError.Bad)` ([errors](#testing.errors)) |
| `setUp`, `tearDown`, fixtures | a function that makes the value, `defer` for what ends it |
| parametrized tests | an array of cases and a loop |
| mocks | pass an interface or a function: `io.Reader`, `fn() -> time.Time` |
| what a program logs | `log.Captured` ([log](#std-log.logger)) |
| a benchmark | `bench "name" { }` ([benchmarks](#testing.bench)) |
