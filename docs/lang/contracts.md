# Contracts {#contracts}

Level: advanced. Read first: [functions](#functions), [structs](#structs).

A function says what it needs and what it promises; a loop and a struct
say what always holds. The conditions are checked when the program runs,
and the compiler uses them as facts: a check it can prove is left out.

| Syntax | Meaning |
|---|---|
| `@requires(cond)` | what a function needs of its callers |
| `@ensures(cond)` | what a function promises when it returns |
| `@result` | in an `@ensures`: the value returned |
| `@old(e)` | in an `@ensures`: `e` as it was when the function started |
| `@invariant(cond)` as a loop body's first line | holds at the start of every turn |
| `@invariant(cond)` among a struct's fields | holds for every value of the struct |
| `@forall(i in a..b, cond)` | in a contract: `cond` holds for every `i` of the range |

```mete
fn abs(x: i64) -> i64 {
	@requires(x > -1000)
	@ensures(@result >= 0)
	if x < 0 { -x } else { x }
}

fn main() {
	print(abs(-5))                      // 5
}
```

A contract is part of what a function says to its callers: `mete doc` and
the editor's hover show its lines under the signature.

## What a function needs {#contracts.requires}

`@requires(cond)` lines stand first in a function's body, before or after
`@inline(...)`, any number of them, in any order. The condition reads the
parameters. It is checked at every call, once the arguments are computed
and before the body runs. When it is false the program panics at the
call: the mistake is the caller's.

```mete
fn get(a: []i64, i: i64) -> i64 {
	@requires(i >= 0 and i < len(a))
	a[i]                                // no index check: the condition holds here
}

fn main() {
	let xs: [..]i64 = [10, 20, 30]
	print(get(xs[..], 1))               // 20
	// print(get(xs[..], 3))            // PANIC: @requires(i >= 0 and i < len(a)) of `get` failed
}
```

Every way into the function checks: a direct call checks before it, and a
function value, an interface's method or a spawned task go through a
small copy that checks and then calls. A function the program does not
call itself (`main`, an `export fn`, a GPU kernel) checks on entry.

## What a function promises {#contracts.ensures}

`@ensures(cond)` is checked each time the function returns, by `return`
or at the end of the body, after its `defer`s. `@result` is the value it
returns; `@old(e)` is `e` computed when the function started, after its
`@requires`. A function that panics promises nothing.

```mete
struct Stack {
	items: [..]i64

	pub fn push(mut self, x: i64) {
		@ensures(len(self.items) == @old(len(self.items)) + 1)
		self.items.append(x)
	}
}

fn main() {
	let mut s := Stack{items: []}
	s.push(4)
	print(len(s.items))                 // 1
}
```

For a function that can fail (`E!T`, `?T`) the promise is about success:
`@result` is the `T`, and a returned error or `none` is not checked.

## What holds in a loop {#contracts.loop}

`@invariant(cond)` as the first line of a `for` or `while` body is checked
at the start of every turn; in a `while`, after the loop's condition. A
`continue` comes back to it too.

```mete
fn sum(a: []i64) -> i64 {
	let mut s := 0
	let mut i := 0
	while i < len(a) {
		@invariant(i >= 0)
		s += a[i]
		i += 1
	}
	s
}

fn main() {
	print(sum([1, 2, 3]))               // 6
}
```

## What holds for a struct {#contracts.struct}

`@invariant(cond)` among a struct's fields says what holds for every
value of it, seen from outside its methods. It is checked:

- after a struct literal is built, and for the zero value of
  `let mut x: S`;
- when a `pub` method that takes `mut self` returns, by `return`, at its
  end or with an error.

A private method may break it for a while, as long as the `pub` method
that calls it puts it back. A panic names the method that left it false.

```mete
struct Range {
	lo: i64
	hi: i64
	@invariant(self.lo <= self.hi)

	pub fn widen(mut self, by: i64) {
		self.lo -= by
		self.hi += by
	}

	pub fn width(self) -> i64 {
		self.hi - self.lo
	}
}

fn main() {
	let mut r := Range{lo: 1, hi: 3}
	r.widen(2)
	print(r.width())                    // 6
	// r.widen(-5)                      // PANIC: @invariant(self.lo <= self.hi) of `Range` failed after `Range.widen`
}
```

An `@invariant` cannot name a `pub` field: another module could store
into it and nothing would check. The field stays private, with a `pub`
method that reads it. Code in the struct's own module may still store
into a private field outside the methods (`r.lo = 100`); that store is not
checked.

```mete
struct Open {
	pub lo: i64
	hi: i64
	// @invariant(self.lo <= self.hi)   // ERROR: an `@invariant` cannot name the `pub` field `lo`
}

fn main() {
	print(Open{lo: 1, hi: 2}.lo)        // 1
}
```

A constant computed when the program is built is checked then: a
constant that breaks an `@invariant` is a compile error.

## For every item {#contracts.forall}

`@forall(i in a..b, cond)` says that `cond` holds for every integer `i`
from `a` up to `b`, `b` left out. It is written only inside a contract:
an `@requires`, an `@ensures` or an `@invariant`. `i` is a new name of the
type of `a` and `b`, known in `cond` only; `cond` only looks, as any
condition does. `@forall`s may be nested, and joined with `and`, `or`,
`not` like any `bool`.

```mete
fn fill(a: []mut i64, v: i64) {
	@ensures(@forall(k in 0..len(a), a[k] == v))
	for i in 0..len(a) {
		@invariant(@forall(k in 0..i, a[k] == v))
		a[i] = v
	}
}

fn distinct(a: []i64) -> bool {
	@ensures(@result == @forall(i in 0..len(a), @forall(j in 0..i, a[i] != a[j])))
	for i in 0..len(a) {
		for j in 0..i {
			if a[i] == a[j] {
				return false
			}
		}
	}
	true
}

fn main() {
	let mut b := [1, 2, 3]
	fill(b, 7)
	print(b)                            // [7, 7, 7]
	print(distinct([1, 2, 1]))          // false
	// let ok := @forall(k in 0..3, k > 0)   // ERROR: `@forall(...)` is known only in a contract
}
```

Checking one costs a loop over the range, and in a loop's `@invariant`
a loop every turn. So a condition with `@forall` is checked in `--dev`
only: in `--release` it makes no code, and it is no
fact for the compiler's own proof of checks. `mete prove` reads it. In
`--dev` a failure shows, after the values the condition reads, the first
`i` for which `cond` is false.

```mete
fn total(a: []i64) -> i64 {
	@requires(@forall(k in 0..len(a), a[k] >= 0))
	let mut s := 0
	for x in a {
		s += x
	}
	s
}

fn main() {
	print(total([1, 2, 3]))             // 6
	// print(total([1, -2, 3]))         // PANIC: @requires(@forall(k in 0..len(a), a[k] >= 0)) of `total` failed
}
```

That failure reads, in `--dev`:

```text
panic: @requires(@forall(k in 0..len(a), a[k] >= 0)) of `total` failed
  at a.mete:11:8
    a → [1, -2, 3]
    k → 1
```

In an `@ensures`, `@old(e)` may read the index of a `@forall` around it:
`@old(a[k])` is item `k` of `a` as it was on entry. The index is not
known on entry, so each parameter path `e` reads (`a`, `self.items`) is
kept whole when the function starts, as `@old(a.clone())` would, and `e`
is computed from those copies; a failure shows them as `@old(a)`.

```mete
fn raise(a: []mut i64, by: i64) {
	@requires(by >= 0 and @forall(k in 0..len(a), a[k] <= 1000))
	@ensures(@forall(k in 0..len(a), a[k] == @old(a[k]) + by))
	for i in 0..len(a) {
		a[i] += by
	}
}

fn main() {
	let mut b := [1, 2]
	raise(b, 3)
	print(b)                            // [4, 5]
}
```

The first argument is the index and its range, `i in a..b`, with a range
of integers; anything else is an error, as is a `cond` that is not
`bool`.

```mete
fn f(a: []i64, x: f64) -> bool {
	// @requires(@forall(k, a[k] > 0))   // ERROR: `@forall` needs an index and its range first
	// @requires(@forall(k in a, true))  // ERROR: `@forall` runs over a range of integers
	// @requires(@forall(k in 0..len(a), a[k]))   // ERROR: condition must be `bool`
	x > 0.0
}

fn main() {
	print(f([1], 1.0))                  // true
}
```

## The sum over a range {#contracts.sum}

`@sum(i in a..b, e)` is the sum of the integer `e` for every `i` from
`a` up to `b`, `b` left out; 0 when the range is empty. It is of `e`'s
type, and is written only inside a contract, as
[`@forall`](#contracts.forall) is, with the same index and range: `i` is
known in `e` only. It is computed in `--dev` only, by a loop (an overflow
of the sum is an overflow panic at the `@sum`); in `--release` a
condition with one makes no code. `mete prove` follows it: a loop that
adds keeps `total == @sum(k in 0..i, a[k])` by its `@invariant`; a sum
of an array's items (`@sum(k in 0..n, a[k])`) is followed through the
stores into the array, so `count[d] += 1` adds one to the sum of
`count` when `d` is in the range, and `a[i] -= 1; a[j] += 1` keeps it.

```mete
fn total(a: []i64) -> i64 {
	@ensures(@result == @sum(k in 0..len(a), a[k]))
	let mut t := 0
	for i in 0..len(a) {
		@invariant(t == @sum(k in 0..i, a[k]))
		t += a[i]
	}
	t
}

fn main() {
	print(total([1, 2, 3]))             // 6
	print(total([]))                    // 0
	// let s := @sum(k in 0..3, k)       // ERROR: `@sum(...)` is known only in a contract
}
```

`e` must be an integer: a `bool` or a float is an error.

```mete
fn f(x: []f64) -> i64 {
	// @requires(@sum(k in 0..len(x), x[k]) > 0.0)   // ERROR: `@sum` adds integers, found `f64`
	len(x)
}

fn main() {
	print(f([1.0]))                     // 1
}
```

## What a condition may do {#contracts.looks}

A condition is a `bool` expression that only looks. It reads parameters
and fields, and calls functions that change nothing outside themselves:
no output, no files or clock, no C, no tasks or locks, no store through a
pointer or a `[]mut` view. A called function may change its own variables
and allocate; nobody else sees that. What a condition may not do is the
error [E0086](#E0086).

A condition may read the heap (`len(self.items)`) and may panic itself:
that panic is reported like any other.

## Checked, or proven {#contracts.proof}

A condition that is not proven is checked in every mode, `--release`
included, as an `assert` is; `--fast` and `@checks(false)` leave contracts
alone. A failure panics with the line as written and, in `--dev`, the
values of what it reads (written on stderr: a program with no I/O, as
in `bare`, gets the message only).

The compiler uses the conditions as facts, the way it uses an `assert`
(see [bounds checks](#lowlevel.checks)):

- in the body, a `@requires` holds from the first line;
- after a call, the callee's `@ensures` hold, with the arguments and the
  result put in; for a call that returns `E!T` or `?T`, they hold for the
  `T` where it is taken out at the call (`try`, `else`, `if let`, a
  `match` arm), not after it was kept in a variable first;
- below a loop's `@invariant`, it holds for the rest of that turn;
- a struct's `@invariant` holds for a parameter of its type and for what
  a call returns, outside its own methods, when nothing in the program can
  break it there: every store into its fields and every call of its
  private `mut self` methods is in its own `mut self` methods, on `self`,
  and those pass `self` as a whole only as the receiver of its own
  methods. A pointer to an item of an array a field holds on the heap
  (`&self.keys[0]`) is no store into the fields when the `@invariant`s
  read only numbers and lengths. A method without `mut self` that no `mut self` method calls
  on its own `self` may pass `self` on (`self.clone()`): it cannot hold
  a broken one.

A condition the facts prove is not checked at all: a `@requires` the
caller's code shows, an `@ensures` the body shows at each way out. An
optimized build makes no code for it either: what only the condition read
is gone with it. Only
conditions made of comparisons of variables, lengths, fields, integers and
their sums and differences (`b <= len(data) - most`), and of a float
variable with a float literal, joined by `and`, become facts; others are
only checked. A float comparison says something only
where it is true: where it is false the value may be `nan`.

```mete
fn index(n: i64, q: f64) -> i64 {
	@requires(q >= 0.0 and q <= 1.0)
	@ensures(@result >= 0 and @result <= n)
	(q * n as f64) as i64
}

fn main() {
	let xs: [..]i64 = [4, 5, 6]
	print(xs[index(len(xs) - 1, 0.5)])  // 5
}
```

Here `0.5` shows the `@requires`, and the `@ensures` shows that
`xs[...]` is in range, so `main` checks nothing. `index` still checks its
`@ensures` when it returns: a float times `n` is not known to stay at most
`n`.

```mete
fn last(n: i64) -> i64 {
	@requires(n > 0)
	@ensures(@result >= 0 and @result < n)
	n - 1
}

fn main() {
	let xs: [..]i64 = [4, 5, 6]
	print(xs[last(len(xs))])            // 6
}
```

`mete check --checks` lists the checks a program still makes; a contract
condition that is not proven is listed as `contract`, with the line that
is not known.

A panic can leave a value with its `@invariant` broken, in the middle of a
`mut self` method. What sees it then, a `defer` or the code after a
`task.catch`, has no `@invariant` as a fact: its checks are made.

A `--release` build leaves out what `mete prove` has proven too
([build without the proven checks](../tools/build-test.md#build-test.proven)).

## Proving with `mete prove` {#contracts.prove}

`mete prove` goes further than the facts: an SMT solver written in
Mete (`std.smt`) is asked about each condition of each function with a
`@requires`, an `@ensures`, a loop `@invariant` or a struct's
`@invariant`: the contracts, and the checks of overflow, index, division
and shift. The answer for each is one of:

| Answer | Meaning |
|---|---|
| `proven` | no run can fail it |
| `refuted` | some run fails it: the inputs of one are shown (exit status 1) |
| `not proven` | the solver found a way to fail it through a value it does not follow; the reasons are listed |
| `out of time` | the solver gave up (a product of two unknown values often makes it) |

```text
a.mete
  fn max
    fail 3:2      contract  `@ensures(@result >= a and @result >= b)`
  fn count
    found of the loop at line 16: `i >= 0`, `i <= n`
    ok   17:3     overflow  `i += 1`
    ok   19:2     contract  `@ensures(@result == n)`
  fn past
    ok   26:3     overflow  `i += 2`
    open 28:2     contract  `@ensures(@result <= n)`

FAIL max (a.mete:3:2)
    contract  `@ensures(@result >= a and @result >= b)`  refuted: a run fails it
      a → 0
      b → 1
      fails: `max(0, 1)`

OPEN past (a.mete:28:2)
    contract  `@ensures(@result <= n)`  not proven
      the loop at line 25 has no `@invariant`

5 conditions in 3 functions: 3 proven, 1 refuted, 1 not proven  in 224.3 ms
```

In the list `ok` is `proven`, `fail` is `refuted`, and `open` is one of the
other two; below it stands why. `--quiet` (`-q`) leaves the list out. On a
terminal the last line says what the solver is doing. Of a project every
program is proven, or the one that `--bin NAME` picks, and of a
[workspace](#build-test.workspace) every member; a function that several
programs use is asked about once.

A generic function is proven for the types a function of the files uses it
with; use in a `test` block does not count. In a library where nothing uses
it, write a small private function that does.

`mete prove --all` proves the functions without a contract too: that no
overflow, index, division or shift of theirs can fail. A helper that is
`refuted` there mostly wants a `@requires`.

`mete prove --suggest` (also with `--all`) looks for that `@requires`: a
condition on the numbers and lengths of the parameters, and the fields
read of them, that would prove conditions left open.

```text
fn le32
  suggested: `@requires(i >= 0 and i <= len(b) - 4)`
    proves 4 of the 4 conditions left
    1 of its 2 calls meet it for certain
      a.mete:23:3  refuted
```

- It is text: the code is not changed, and an answer above it neither (a
  `refuted` condition stays so, exit status 1).
- It is cut down until nothing can be left out (within a bound on the
  tries), but a weaker condition may do as well: the ones tried compare a
  number with 0, a literal of the code, a length or another parameter, or
  keep a sum or product in range.
- Where the items of a slice or an array parameter are what is used (as an
  index, a shift amount, a divisor), all of them are bounded:
  `@forall(k in 0..len(lengths), lengths[k] >= 0 and lengths[k] < 16)`.
  Written in, it costs a loop at each call in `--dev`, nothing in
  `--release`.
- Some run meets it and comes to each check it proves: a condition that
  only keeps every run away from the check is not shown.
- It is asked at each call of the function in the same files, as if it
  were written: calls not proven to meet it are listed (five at most, the
  refuted first). A call through
  a function value or an interface is not seen, nor one from another
  package.
- Where a call does not meet it, the caller is searched in its turn, for
  that call beside its own conditions, and so on up to a function that
  meets it by a check of its own or is not called here:

  ```text
  fn header
    suggested: `@requires(len(data) >= 16)`
      for the call of `pair` at a.mete:15:2
      its call meets it
  ```

  This is so of a function without a check of its own, and without
  `--all` of one without a contract, too.
- Such a call *passes it on*. One that some run of the caller breaks
  although the caller's own suggestion holds is `refuted`, with what the
  caller was given in that run: there a check is missing, or the caller
  is wrong.
- Functions that call each other are searched in rounds, each with what
  the others were found to need, until nothing changes. Where that has no
  end (each call needs one more item) each keeps what its own conditions
  need.
- The last line is on all of them together: what `mete prove` would say
  of the files with each written in, where the calls owe them too:

  ```text
  8 conditions in 2 functions: 4 proven, 4 refuted
  with all 3 suggestions written in: 17 conditions in 4 functions: 17 proven
  ```
- For a `pub` function the report adds that its users must then meet it;
  returning an `Error` is the other way.
- What the `pub` methods of a struct need of its private fields is
  suggested once, as the struct's `@invariant`, when it is proven to hold
  for every value made in the same files and to be kept by its methods;
  the calls it makes meet what their functions need are named with it:

  ```text
  struct Reader
    a.mete:1:8  suggested: `@invariant(self.pos >= 0 and self.pos <= len(self.data))`
      proves 2 of the 2 conditions left in the functions it helps
      proven to hold for every value made here and to be kept by its methods
  ```

  Where something breaks it (a `pub` field, a `seek` that stores what it
  is given), each method has its own `@requires` instead. Written in, it
  is checked like any `@invariant`.

The search asks the solver many times: a large function with loops takes
up to a minute.

Each function is proven alone (as Dafny does):

- its `@requires` hold from its first line;
- a call is its callee's contract: the callee's `@requires` is a
  condition at the call, its `@ensures` hold after it; what a callee
  returns, or changes through a `mut` argument, is known only by them (a function of numbers: by its body too,
  [lemmas](#contracts.lemmas)). Given one field (`mix(self.state)`), it
  changes that field: the others are what they were;
- a struct's `@invariant` also holds for `self` at the start of its `pub`
  methods (but the destructor, those an `@invariant` itself calls and
  `format`), when nothing in the program can break it outside its methods.
  In return a method that calls a `pub` one on its own `self` owes it
  there: a condition of the caller, `refuted` where `self` is broken at
  the call. This is the prover's only: a build neither
  checks nor assumes it there, and a private method starts with its
  `@requires` alone;
- a small callee without `@ensures` (a dozen lines, no loop, not calling
  itself) is read at the call instead: its result and its changes are what
  its body computes. Its own checks are its own conditions, not the
  caller's: they have passed when it returns;
- of what any other function gives back, its `@ensures` is known, and
  simple facts the prover finds itself where a condition is left: of the
  numbers and lengths in its result and in its `mut` arguments, against
  0, the literals of its code, its parameters and their values before the
  call (`len(@result) >= n`, `self.pos` at least as before the call), and
  of the items it stores (`@forall(k in 0..len(@result), @result[k] ==
  v)`). Each is proven wherever the function returns, for all arguments
  its `@requires` allows, with those of its loops (below). The report
  shows them when a proof needed them (``found of what `filled` gives
  back: ...``). Nothing is found of a function that calls itself, also
  through others, nor of a call through a value or an interface;
- a loop is cut at its `@invariant`s (several in a row are one): they
  must hold on the way in and be kept by a turn, and are all that is
  known at a turn's start; after the loop, what a turn left and the exit
  test. Of a loop without one only what its code shows by its shape is
  known: an array it only stores items into keeps its length, a counter
  it only grows by checked `+=` (or the step of a `for` over a range)
  keeps at least its value on the way in, one it only shrinks at most.
  Of a struct it changes only through some fields (`self.state[i] = x`)
  the other fields are what they were on the way in.
  A loop of a few turns counted out in the code (`for k in 0..6`: at most
  8 turns, no loop inside) is not cut at all: it is walked turn by turn,
  so what it computes is known as it is, and a wrong condition after it
  is refuted by a run;
- where some condition of a function is then left, the prover looks for
  simple invariants of its loops itself: a number the loop changes against
  0, against what the code compares it with (`i <= len(a)`), against its
  value before the loop, the end of a range that may be below 0
  (`i <= n` or `i <= 0`), two counters that move together
  (`o - g * 4` stays), and a number against a counter every turn moves,
  which it stays behind or ahead of (`used - i` at most as before the
  loop, for a `used += 1` only some turns do). Each is proven, on the way in and after a turn,
  before it is used. The report shows them when a proof needed them
  (`found of the loop at line 16: ...`); the code is not changed. When
  those on numbers are not enough, facts on every item the loop stores or
  appends are tried the same way: that it equals the value stored
  (`@forall(k in 0..i, a[k] == v)`), the item of another array
  (`out[k] == a[k]`), or keeps the bound the value has (`seen[k] < 16`).
  Very large functions are left out of this, and any less simple fact is
  still written as an `@invariant`;
- an index under `@checks(false)` is asked too, as an `unchecked index`:
  the build checks nothing there, so one that is not proven is what the
  program rests on. What follows it is proven as if it had been in range.
  A sum under `@checks(false)` may wrap and is no condition;
- integers, `char` and `bool` are followed exactly, with their overflow;
  tuples and struct fields as their parts (joined part by part after an
  `if`); slices, arrays, dynamic arrays
  and strings by their lengths, with `append`, `pop` and the like. A
  length is assumed to be at most what memory can hold: 2^57 bytes of
  items, the widest address space there is, so
  `len(a) + 8` does not overflow. Items of size 0 take no memory, and
  their number is any;
- the items of arrays of integers, `char`s and `bool`s too: a
  store is seen by every read after it, through the array or a slice of
  it; `append` stores at the old length; `insert`, `remove`, `sort`
  and appending another array leave the items unknown, the length known.
  The parameters' items are apart, as the language rules
  ([no overlap](types/arrays.md#arrays.no-overlap)). A call's `[]mut`
  argument and `mut` array have, after it, the items its `@ensures`
  says; a loop, those its `@invariant`s say of the items it stores
  into (an array it does not store into keeps its items);
- a variable a pointer reaches (`&x`, `&x.f`) is not known at any read
  the making of a pointer may come before:
  a store through the pointer does not name it. Before any is made in
  the function it is a variable like the others. Of an array one of whose
  items is pointed at (`&a[0]`) only the length is. A view that a call or
  a pointer gives may show the items of any array: a store through it
  makes them unknown, and theirs its own;
- an optional (`?T`) and an error union (`E!T`) are followed as two
  parts: whether there is a value, and the value. So after
  `let v := try f()`, an `if let`, an `else` or a `some(v)` arm, `v` is
  what was put in on the ways that gave one. Which error a union holds
  is out of scope;
- a [`@forall`](#contracts.forall) is a fact where it holds (a
  `@requires`, a callee's `@ensures`, an `@invariant` at a turn's start)
  and a condition where it must (each index of its range), and `@sum`
  the sum of its terms. An item of floats, structs or strings, a float,
  a pointer, a map or a `dyn` value is out of scope: a
  condition that depends on one is never proven by luck, and never
  called refuted either.

`refuted` is kept for a run the inputs alone make: the values shown are
the parameters (their lengths, the fields read of them, the items of the
arrays read: `a → [5, 0]`), and when they are all the parameters, the
call that fails, ready to paste into a test. A condition with a
`@forall` or `@sum` whose range is long is asked again with each range
at most 16 long: the solver checks its answer over the whole range, so
a run is found among the short ones. A way
to fail that goes through what a callee returns or through a turn of a
loop may be no run (the contract or the invariant may say too little): it
is `not proven`, with that reason (`` what `abs` gives back is known only
by its `@ensures` ``, `` the loop at line 5 is known only by its
`@invariant` ``).

The solver has a budget of work for each condition, the same on every
machine; past it the answer is `out of time`. Functions, and the many
conditions of one, are proven side by side; the report does not depend on
how many cores there are. `--timeout MS` gives each
condition a time instead. `--smt` prints the SMT-LIB script instead of
solving it: any SMT-LIB solver reads it (`z3 -in`). A module of the
standard library is proven by its path
(`mete prove lib/std/compress/huffman.mete`). A condition lists at most
three reasons, those about its own values first.

## Functions that say what is meant, and lemmas {#contracts.lemmas}

A condition may call a function (it [only looks](#contracts.looks)), so
what a piece of code means can be written as a function, and a fact about
it as another one. `mete prove` reads both:

- a function whose parameters, variables and result are numbers, `bool`s
  and `char`s, and that calls only such functions, is a function of its
  arguments: two calls with equal arguments give the same, in the code
  and in conditions alike, however the arguments were computed;
- at a call its body is known too, `@ensures` or not, read once: of `pow2(k)` it is known
  that it is `1` or `2 * pow2(k - 1)`, and of that `pow2(k - 1)` only what
  the `@ensures` of `pow2` says;
- a **lemma** is a function with an `@ensures` and nothing to give back.
  Calling it makes its `@ensures` known for those arguments, once its
  `@requires` holds there. A lemma that needs every step of a recursive
  function calls itself for the step before: a proof by induction.

```mete
fn pow2(k: i64) -> i64 {
	@requires(k >= 0 and k < 62)
	@ensures(@result >= 1 and @result <= 1 << (k as u64))
	if k == 0 { 1 } else { 2 * pow2(k - 1) }
}

// One step of the body is enough: nothing to write.
fn pow2_doubles(k: i64) {
	@requires(k >= 1 and k < 62)
	@ensures(pow2(k) == 2 * pow2(k - 1))
}

// Every step: the lemma for `k - 1` is what the one for `k` rests on.
fn pow2_is_shift(k: i64) {
	@requires(k >= 0 and k < 62)
	@ensures(pow2(k) == 1 << (k as u64))
	if k > 0 {
		pow2_is_shift(k - 1)
	}
}

fn main() {
	pow2_doubles(5)
	pow2_is_shift(5)
	print(pow2(5))                      // 32
}
```

All three are `proven` by `mete prove`, the overflow check of
`2 * pow2(k - 1)` among them.

### Over an array's items {#contracts.predicates}

A function whose body, after its contract's lines, is one expression may
read [`@forall`](#contracts.forall) and [`@sum`](#contracts.sum): it
says once what the contracts of a module mean. It is a function like any
other, a loop when it runs. A condition that calls one, straight or
through another such function, costs what the quantifier costs: it is
checked in `--dev` only. `mete prove` reads the function where it is
called, as if the quantifier stood there.

```mete
fn sorted(a: []i64) -> bool {
	@forall(i in 0..len(a) - 1, a[i] <= a[i + 1])
}

fn smallest(a: []i64) -> i64 {
	@requires(len(a) > 0 and sorted(a))
	@ensures(@forall(i in 0..len(a), @result <= a[i]))
	a[0]
}

fn main() {
	let up: [..]i64 = [1, 2, 5]
	print(sorted(up[..]))               // true
	print(smallest(up[..]))             // 1
	let down: [..]i64 = [5, 2, 1]
	// print(smallest(down[..]))        // PANIC: @requires(len(a) > 0 and sorted(a)) of `smallest` failed
}
```

What `smallest` promises above does not follow from `sorted` in one
step: that the first item is below the `i`th takes `i` steps. A lemma
proves it by induction, and `smallest` calls the lemma for every item:

```mete
fn sorted(a: []i64) -> bool {
	@forall(i in 0..len(a) - 1, a[i] <= a[i + 1])
}

fn first_is_least(a: []i64, i: i64) {
	@requires(sorted(a) and i >= 0 and i < len(a))
	@ensures(a[0] <= a[i])
	@decreases(i)
	if i > 0 {
		first_is_least(a, i - 1)
	}
}

fn smallest(a: []i64) -> i64 {
	@requires(len(a) > 0 and sorted(a))
	@ensures(@forall(i in 0..len(a), @result <= a[i]))
	for i in 0..len(a) {
		@invariant(@forall(k in 0..i, a[0] <= a[k]))
		first_is_least(a, i)
	}
	a[0]
}

fn main() {
	let up: [..]i64 = [1, 2, 5]
	print(smallest(up[..]))             // 1
}
```

Every condition of it is `proven` by `mete prove`.

## Calls that end {#contracts.decreases}

`@decreases(e)` is a line of a contract, written once on a function's
first lines: `e` is an `i64` of the parameters the function only looks
at (not a `mut` or `own` one). At every call of the function in its own
body, `e` of the arguments is below `e` of the parameters and at least
0. So the calls end: their measures are a falling row of numbers that
never goes below 0.

It is a condition like the others: `mete prove` proves it or shows the
run that breaks it, and one not proven is checked when the program runs.

```mete
fn sum_to(n: i64) -> i64 {
	@requires(n >= 0 and n < 1000)
	@decreases(n)
	if n == 0 { 0 } else { n + sum_to(n - 1) }
}

fn climb(k: i64) -> i64 {
	@requires(k >= 0 and k <= 10)
	@decreases(10 - k)                  // rising to a bound: the distance falls
	if k == 10 { 0 } else { 1 + climb(k + 1) }
}

fn wrong(k: i64) -> i64 {
	@decreases(k)
	if k >= 3 { 0 } else { wrong(k + 1) }
}

fn main() {
	print(sum_to(10))                   // 55
	print(climb(4))                     // 6
	// print(wrong(0))                  // PANIC: @decreases(k) of `wrong` failed
}
```

A [lemma](#contracts.lemmas) that calls itself is a proof by induction
only with a `@decreases`: without one, what it promises holds wherever
its calls return, and nothing says they do.

A proof costs nothing when the program runs. In an optimized build a
call that does nothing a program can see is no code: of a function that
only computes numbers, cannot panic (its checks are proven, by the
compiler or by `mete prove`) and returns (it has no
loop, and calls itself only with a `@decreases`). So is the test of a
proven condition that calls such functions, `@ensures(@result ==
pow2(k))`: with `pow2_is_shift(k)` proven and called before a
`1 << (k as u64)`, the shift is all that runs.

`@decreases` covers a function that calls itself. Functions that call
each other in a ring, and loops, have no measure yet.

## Edge cases {#contracts.edges}

```mete
struct Meter {
	n: i64 = 0

	@invariant(self.n >= 0)

	fn add(mut self, by: i64) {
		@requires(by >= 0)
		@ensures(self.n == @old(self.n) + by)
		self.n += by
	}
}

fn find(xs: []i64, v: i64) -> ?i64 {
	@ensures(xs[@result] == v)              // of a `?i64`: the value, when there is one
	for i, x in xs {
		if x == v { return i }
	}
	none
}

fn main() {
	let mut m := Meter{}
	m.add(2)
	print(m.n)                                  // 2
	print(find([4, 5], 5))                      // 1
	print(find([4, 5], 6))                      // none
}
```

- `@requires` is looked at before the body, `@ensures` at every way out
  with a value; when an error or `none` is given back `@ensures` is not
  asked, so `@result` there is the value itself.
- `@old(e)` keeps the value `e` had when the function began; a list is kept
  as a copy, which costs.
- A condition may call functions that only look; one that changes something
  is an error ([looks](#contracts.looks)).

## Not here {#contracts.not}

| Looked for | In Mete |
|---|---|
| checks that are left out of a release | `--release` keeps them; `--proven` leaves out what is proven |
| `assert` for the caller's mistakes | `@requires`: the message names the call |
| a type for "positive number" | `@requires`, or a struct with an `@invariant` |
