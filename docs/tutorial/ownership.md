# Tutorial: who a value belongs to {#tutorial-ownership}

Mete gives memory back by itself, without a garbage collector: each value has
one owner, and goes when its owner goes. You notice it in one place only, with
lists, maps, and structs that hold them.

## Small values are copied {#tutorial-ownership.copy}

Numbers, `bool`, `str`, and structs of only such fields:

```mete
fn main() {
	let a := "bread"
	let b := a
	print("{a} {b}")                            // bread bread
}
```

## Lists move {#tutorial-ownership.move}

Copying a list of a million items by accident would be slow. So `=` hands the
list over, and the old name is finished:

```mete
fn main() {
	let a: [..]i64 = [1, 2]
	let b := a
	print(len(b))                               // 2
	// print(len(a))  // ERROR: a moved
}
```

When two are really wanted, say it:

```mete
fn main() {
	let a: [..]i64 = [1, 2]
	let mut b := a.clone()
	b.append(3)
	print("{len(a)} {len(b)}")                  // 2 3
}
```

## Functions only look {#tutorial-ownership.params}

Passing a list to a function moves nothing. What a parameter says is what
happens:

| Parameter | The function | Afterwards you |
|---|---|---|
| `xs: []i64`, `x: T` | reads it | have it still |
| `x: mut T` | changes it | have it, changed |
| `x: own T` | takes it | do not have it |

```mete
fn count(xs: []i64) -> i64 { len(xs) }

fn add_one(xs: mut [..]i64) { xs.append(1) }

fn finish(xs: own [..]i64) -> i64 { len(xs) }

fn main() {
	let mut xs: [..]i64 = []
	add_one(xs)
	add_one(xs)
	print(count(xs))                            // 2
	print(finish(xs))                           // 2
	// print(count(xs))  // ERROR: xs moved into finish
}
```

`append` takes with `own` too: a list put into another list belongs to that
one from then on.

## When the compiler says no {#tutorial-ownership.fix}

| It says | Most often you want |
|---|---|
| the value was moved | to pass it to a function that reads (`x: T`), or `.clone()` |
| moving out of an item, `let x := rows[i]` | `rows[i].clone()`, or to use `rows[i]` where it stands |
| the list is changed while a loop walks over it | to loop over the numbers: `for i in 0..len(xs)` |

## Try it {#tutorial-ownership.try}

Write a function that takes a list with `own`, sorts it and gives it back.
Why does the caller need no `clone`?

Next: [files](#tutorial-files). The rules in full: [memory](#memory).
