# Copies: clone {#clone}

Level: intermediate. Read first: [ownership](#memory.ownership).

## clone {#any.clone}

    x.clone() -> T

A copy of the value that shares nothing with the original: a dynamic
array's items, a map's entries, a struct's fields are copied all the way
down. Every type has it but one with a destructor, whose value has one owner: such
a type writes a `clone` of its own, or has none.

`=` copies plain values (numbers, `bool`, fixed arrays of them) and moves
the rest; `clone` is how a moved kind of value is copied on purpose.

```mete
fn main() {
	let a := [..][1, 2, 3]
	let mut b := a.clone()
	b.append(4)
	print(a)                    // [1, 2, 3]
	print(b)                    // [1, 2, 3, 4]
}
```
