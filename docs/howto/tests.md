# Write a test and a benchmark {#howto-tests}

Tests stand beside the code, in the same file:

```mete
fn slug(title: str) -> str {
	title.trim().lower().replace(" ", "-")
}

test "a slug has no spaces" {
	assert(slug(" Salom Dunyo ") == "salom-dunyo")
}

test "a number is read" {
	assert("42".parse_int() == 42)
}

bench "slug" {
	slug("Bir ikki uch to'rt besh")
}

fn main() {
	print(slug("Salom Dunyo"))                  // salom-dunyo
}
```

| Command | Runs |
|---|---|
| `mete test` | the tests of the project |
| `mete test slug` | those with `slug` in their name |
| `mete test --failed` | what failed last time |
| `mete bench` | the benchmarks, optimized |

A failing `assert(a == b)` shows both sides. A folder for a test:
`std.testing.tmp()`. More: [tests](#testing), [picking tests](#build-test.select).
