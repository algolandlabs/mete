# std.semver {#std-semver}

`std.semver` reads and compares version numbers (`1.4.2`), and tells
which of them a requirement (`^1.4`) takes. `mete doc std.semver` lists
every item.

```mete
const semver := @import("std").semver

fn main() -> ! {
	let v := try semver.parse("1.4.2")
	print(v > try semver.parse("1.4.2-rc.1"))   // true
	print(v.bump_minor())                       // 1.5.0
	let wanted := try semver.parse_req("^1.4")
	print(wanted.matches(try semver.parse("1.9.0")))     // true
	print(wanted.matches(try semver.parse("2.0.0")))     // false
	print(wanted.best([try semver.parse("1.4.0"), try semver.parse("1.7.1")]))   // 1.7.1
}
```

| Requirement | Takes |
|---|---|
| `^1.4`, `1.4` | 1.4.0 and later, before 2.0.0 |
| `^0.4` | before 0.5.0: below 1 the second number is the one that breaks |
| `~1.4.2` | before 1.5.0 |
| `=1.4.2` | that one |
| `>=1.2, <2` | both |
| `1.*`, `*` | any there |

## Edge cases {#std-semver.edges}

| Case | What happens |
|---|---|
| `1.4`, `v1.4.2` | `parse` fails with `SemverError.Invalid(pos, message)`; `parse_lenient` takes them |
| `1.10.0` and `1.9.0` | by number: 1.10.0 is later |
| `1.5.0-beta` with `^1.4` | not taken: a pre-release only when the requirement names one of the same version |
| `1.0.0+a` and `1.0.0+b` | `cmp_precedence` says equal; `<` puts them in order, so a list always sorts the same |
