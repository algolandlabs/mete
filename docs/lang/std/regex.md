# std.regex {#std-regex}

`std.regex` finds text by a pattern: is it there, where, its parts,
replacing it, splitting by it. The syntax is RE2's (the one of Go and
Rust), and every search takes time linear in the text, whatever the
pattern: there are no backreferences and no lookaround. `mete doc
std.regex` lists every item.

```mete
const regex := @import("std").regex

fn main() -> ! {
	let re := try regex.Regex.new(`(\w+)@(\w+)\.com`)
	let text := "mail ali@mete.com and vali@uz.com now"
	print(re.is_match(text))                    // true
	print(re.find(text))                        // 5..17 "ali@mete.com"
	print(re.replace_all(text, "$2:$1"))        // mail mete:ali and uz:vali now
	for m in re.matches(text) {
		print(m.text)
	}
}
```

A pattern is written in backticks: a raw string, in which `\` and `{` are
themselves ([strings](#str.raw)). In a `"…"` string every `\` is doubled
and `{` starts an interpolation.

`Regex.new` compiles the pattern, which is the costly step: make a `Regex`
once and use it for every text. A pattern that is wrong is an error
there, not at the search.

## Finding {#std-regex.find}

| Call | Gives |
|---|---|
| `re.is_match(text)` | whether the pattern is anywhere in the text |
| `re.find(text)` | the first match, or `none` |
| `re.find_at(text, start)` | the first match at or after a byte offset |
| `re.find_all(text)` | every match, as an array |
| `re.matches(text)` | the same, one at a time in a `for` |

A `regex.Match` has `text`, and `start` and `end`: byte offsets into the
text, always between characters, so `text[m.start..m.end]` is the match.
Matches do not overlap: the search for the next begins where the last
ended.

A pattern is found anywhere in the text. To ask whether the whole text is
the pattern, anchor it: `^\d+$`.

```mete
const regex := @import("std").regex

fn main() -> ! {
	let number := try regex.Regex.new(`\d+`)
	print(number.find("ab 12 cd 345"))          // 3..5 "12"
	print(number.find("none here"))             // none
	print(len(number.find_all("ab 12 cd 345"))) // 2
	print(number.is_match("ab12"))              // true

	let whole := try regex.Regex.new(`^\d+$`)
	print(whole.is_match("ab12"))               // false
	print(whole.is_match("12"))                 // true

	let accent := try regex.Regex.new(`é+`)
	print(accent.find("aéé!"))                  // 1..5 "éé"
}
```

## Groups {#std-regex.groups}

`( )` is a group, and `captures` gives a match with its groups: group 0
is the whole match, the others count from 1 by their opening bracket. A
group may have a name: `(?P<year>\d{4})` or `(?<year>\d{4})`.

```mete
const regex := @import("std").regex

fn main() -> ! {
	let date := try regex.Regex.new(`(?P<year>\d{4})-(?P<month>\d{2})(-(\d{2}))?`)
	let caps := date.captures("on 2026-12 ok") else {
		return
	}
	let year := caps.name("year") else {
		return
	}
	print(year.text)                            // 2026
	print(year.start)                           // 3
	print(caps.get(2))                          // 8..10 "12"
	print(caps.get(4))                          // none
	print(caps.len())                           // 5
	print(date.names())                         // ["year", "month", "", ""]
}
```

A group that took no part in the match (an optional one, the other side
of an `|`) is `none`, as is a number or a name the pattern has not.
`(?:…)` groups without counting. `captures_all` gives every match with
its groups; `captures_at(text, start)` begins at an offset.

## Replacing {#std-regex.replace}

| Call | Replaces |
|---|---|
| `re.replace(text, with)` | the first match |
| `re.replace_all(text, with)` | every match |
| `re.replace_n(text, with, n)` | the first `n` |
| `re.replace_fn(text, f)` | every match by what `f(match)` gives |

In `with`, `$1` and `$name` are a group, `$0` the whole match, `$$` a
dollar sign. A name runs on over letters, digits and `_`, so `$1x` is the
group named `1x` (there is none: empty); `${1}x` is group 1 and an `x`.
With braces the text is written in backticks, since `{` in a `"…"` string
is an interpolation.

```mete
const regex := @import("std").regex

fn main() -> ! {
	let re := try regex.Regex.new(`(\w+)@(\w+)`)
	print(re.replace_all("ali@mete, vali@uz", "$2:$1"))           // mete:ali, uz:vali
	print(re.replace("ali@mete, vali@uz", "X"))                   // X, vali@uz
	print(re.replace_all("ali@mete", `${2}_at_$1`))               // mete_at_ali
	print(re.replace_fn("ali@mete", fn(m: regex.Match) -> str { m.text.upper() }))    // ALI@METE

	let spaces := try regex.Regex.new(`\s+`)
	print(spaces.replace_all("a   b \t c", " "))                  // a b c
}
```

A text to put in as it is, with its `$` signs, goes through
`replace_fn`. `caps.expand(template)` is the same filling-in for one
match.

## Splitting {#std-regex.split}

```mete
const regex := @import("std").regex

fn main() -> ! {
	let comma := try regex.Regex.new(`\s*,\s*`)
	print(comma.split("a , b,c ,d"))            // ["a", "b", "c", "d"]
	print(comma.splitn("a , b,c ,d", 2))        // ["a", "b,c ,d"]
	print(comma.split(",a,"))                   // ["", "a", ""]
	print(comma.split(""))                      // [""]
}
```

A separator at an end of the text leaves an empty piece there, as
`str.split` does. For a fixed separator `text.split(",")` needs no
pattern.

## The syntax {#std-regex.syntax}

| Written | Matches |
|---|---|
| `a`, `é`, `\.` | that character; `\` before a mark makes it plain |
| `.` | any character but a line break (any at all with `(?s)`) |
| `[abc]`, `[a-z0-9]`, `[^abc]` | one of a set; one not of it |
| `\d`, `\w`, `\s` | a digit, a word character (`[0-9A-Za-z_]`), a space; ASCII only without `(?u)` |
| `\D`, `\W`, `\S` | their opposites |
| `[[:alpha:]]`, `[[:digit:]]`, … | the POSIX sets, inside brackets |
| `\pL`, `\p{Greek}`, `\P{…}` | a Unicode class: a letter, a script; not of it |
| `x*`, `x+`, `x?` | zero or more, one or more, zero or one: as many as can be |
| `x{3}`, `x{2,}`, `x{2,5}` | counted |
| `x*?`, `x+?`, `x??`, `x{2,5}?` | the same, as few as can be |
| `(x)`, `(?:x)`, `(?P<name>x)`, `(?<name>x)` | a group; one that is not counted; a named one |
| `a\|b` | either; the first that matches wins |
| `^`, `$` | the start and the end of the text (of a line with `(?m)`) |
| `\A`, `\z` | the start and the end of the text, whatever the flags |
| `\b`, `\B` | a word's edge; not one |
| `\n`, `\t`, `\x41`, `\x{1F600}` | a character by its escape or code |
| `\Q…\E` | everything between as plain text |

| Flag | Does |
|---|---|
| `(?i)` | letters match in either case |
| `(?m)` | `^` and `$` are the edges of each line |
| `(?s)` | `.` matches a line break too |
| `(?u)` | `\d`, `\w`, `\s`, `\b` know all of Unicode |
| `(?U)` | turns round which repetitions are greedy |
| `(?i:…)` | a flag for a group only |

```mete
const regex := @import("std").regex

fn main() -> ! {
	print((try regex.Regex.new(`(?i)hello`)).is_match("HeLLo"))            // true
	print(len((try regex.Regex.new(`(?m)^\w+$`)).find_all("ab\ncd\n")))    // 2
	print((try regex.Regex.new(`a.c`)).is_match("a\nc"))                   // false
	print((try regex.Regex.new(`(?s)a.c`)).is_match("a\nc"))               // true
	print((try regex.Regex.new(`<.+>`)).find("<a><b>"))                    // 0..6 "<a><b>"
	print((try regex.Regex.new(`<.+?>`)).find("<a><b>"))                   // 0..3 "<a>"
	print((try regex.Regex.new(`\w+`)).find("қала 1"))                     // 9..10 "1"
	print((try regex.Regex.new(`(?u)\w+`)).find("қала 1"))                 // 0..8 "қала"
	print((try regex.Regex.new(`\pL+`)).find("қала 1"))                    // 0..8 "қала"
}
```

A text that is not a pattern (a name a user typed) is made one by
`regex.escape(text)`, which puts a `\` before every mark.

Of two ways to match at the same place the first written wins: `a|ab` on
`ab` finds `a`. `re.longest()` gives a `Regex` that takes the longest
(`ab`), as POSIX tools do.

## Several patterns at once {#std-regex.set}

A `regex.RegexSet` says which of several patterns are in a text, in one
pass over it.

```mete
const regex := @import("std").regex

fn main() -> ! {
	let set := try regex.RegexSet.new([`\d+`, `[a-z]+`, `^$`])
	print(set.matches("abc 12"))                // [0, 1]
	print(set.matches(""))                      // [2]
	print(set.is_match("!!"))                   // false
}
```

It gives the patterns' indexes, not where they matched: for that, the
`Regex` of the one that did.

## Errors {#std-regex.errors}

`Regex.new` fails with a `regex.RegexError`; `pos` is a byte offset in
the pattern.

| Error | The pattern |
|---|---|
| `Syntax(pos, message)` | is not one: `(a`, `[a-`, `*a`, `a{2,1}`, `\q`, a group name twice, an unknown `\p{…}` |
| `Unsupported(pos, what)` | asks for what this engine leaves out: a backreference `\1`, lookahead `(?=…)` `(?!…)`, lookbehind `(?<=…)` `(?<!…)` |
| `TooBig(limit)` | compiles to more than the limit: `(a{1000}){1000}` |

```mete
const regex := @import("std").regex

fn check(pattern: str) -> str {
	let re := regex.Regex.new(pattern) else |e| {
		return match e {
			Syntax(pos, message) => "at {pos}: {message}"
			Unsupported(pos, what) => "at {pos}: no {what} here"
			TooBig(limit) => "too big (over {limit})"
		}
	}
	"ok, {re.capture_count()} groups"
}

fn main() {
	print(check(`(a)(b)`))                      // ok, 2 groups
	print(check(`(a`))                          // at 0: missing closing `)`
	print(check(`*a`))                          // at 0: missing argument to repetition operator
	print(check(`(a)\1`))                       // at 3: no backreference `\1` here
	print(check(`(a{1000}){1000}`))             // too big (over 100000)
}
```

A search itself cannot fail: no pattern makes it slow, and no text is too
long for it.

## Edge cases {#std-regex.edges}

| Case | What happens |
|---|---|
| a pattern that can match nothing at all (`x*`) | an empty match at every place nothing else matches: `x*` on `axxb` gives `""` at 0, `xx` at 1, `""` at 4 |
| the empty pattern | matches every text, at 0 |
| `$` and a line break at the text's end | `^\d+$` does not match `"123\n"`: `$` is the very end without `(?m)` |
| `\w` and a letter outside ASCII | not a word character without `(?u)`: `\w+` on `oʻzbek` finds `o` |
| `\d` and digits of other scripts | not digits without `(?u)` |
| `.` and a character of several bytes | one `.` is one character; offsets stay in bytes |
| a group inside a repetition `(a)+` | the group is its last turn |
| `$1x` in a replacement | the group named `1x`: empty; write `${1}x` in backticks |
| `"${1}"` in a `"…"` string | the string's own `{1}`: the text becomes `$1` |
| a match at an offset given to `find_at` in the middle of a character | offsets come from matches, which are always between characters |
| a `Regex` used by many tasks | may be: a search changes nothing in it |

## Not here {#std-regex.not}

| Looked for | Is |
|---|---|
| `re.match`, `re.fullmatch`, `matches()` of the whole text | `^…$` in the pattern and `is_match` |
| `re.search`, `Regex::find` | `re.find(text)` |
| `re.sub`, `replaceAll`, `Regex::replace_all` | `re.replace_all(text, with)`; groups are `$1`, not `\1` |
| `re.findall`, `matchAll` | `re.find_all(text)`, `re.captures_all(text)` |
| `/pattern/flags`, `re.I`, `re.M` | flags inside the pattern: `(?i)`, `(?m)`, `(?s)` |
| backreferences `\1` in a pattern, lookahead, lookbehind | not in this engine: match more and look at the groups in code |
| a pattern in a `"…"` string | backticks, or every `\` doubled and `{` written `\{` |
| `re.compile` at each call | `Regex.new` once, kept in a `let` or a field |
| a glob (`*.txt`) | not a regex: `path.matches(pattern, name)`, `fs.glob(pattern)` |
| `str.contains`, `starts_with`, `split`, `replace` | methods of `str`, for a fixed text: no pattern needed ([str](#str.methods)) |
