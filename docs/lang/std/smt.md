# std.smt {#std-smt}

`std.smt` is a SAT solver written in Mete, the core of `mete prove`'s
solver. It answers whether a formula in conjunctive normal form
(clauses, each "one of these literals is true") has a model, and gives
the model or, under assumptions, which assumptions cannot hold together.

| Item | What it is |
|---|---|
| `smt.SatSolver.new()` | a solver with no variables and no clauses |
| `s.var()` | a new `Var`; `v.pos()` is it, `v.neg()` its negation (`Lit`s), `l.negate()` the other one |
| `s.add_clause(lits)` | adds "one of `lits` is true"; `false` when the clauses are now unsatisfiable |
| `s.solve()` | an `Answer`: `Sat`, `Unsat`, or `Unknown` (the conflict or time limit was reached) |
| `s.solve_assuming(lits)` | the same with each literal of `lits` taken as true for this call only |
| `s.value(l)` | after `Sat`: the literal's value in the model |
| `s.core()` | after `Unsat` under assumptions: the assumptions that cannot all be true (empty when the clauses alone are unsatisfiable) |
| `s.set_conflict_limit(n)` | stop a `solve` with `Unknown` after `n` more conflicts; `-1` (the default): no limit |
| `s.set_time_limit(ms)` | stop a `solve` with `Unknown` once it took `ms` milliseconds; `-1` (the default): no limit |
| `s.check_proofs()` | before the first clause: have each `Unsat` checked ([proofs](#std-smt.proofs)); `s.proof_error()` is then "" or why a step was refused |
| `s.stats()` | conflicts, decisions, propagations, restarts, reductions, learned clauses, those made shorter, steps of local search, so far |
| `smt.dimacs.parse(text)` | a DIMACS CNF text as a `Cnf` (`vars`, `clauses`); `cnf.solver()` loads it into a solver |

Clauses can be added between calls of `solve`; what the solver learned
stays. A literal of a variable the solver did not make panics.

## Terms and scripts {#std-smt.terms}

Above the SAT core, `smt.Solver` takes terms: Bool terms and bit-vectors
with SMT-LIB's operations. Terms are hash-consed: the same term made
twice is one `Term`.

| Item | What it is |
|---|---|
| `smt.Solver.new()` | a solver with its term store `s.terms` |
| `s.terms.constant(name, width)` | a constant: Bool for width 0, a bit-vector of `width` bits, or an array for a `width` from `smt.terms.array_sort(index, item)` |
| `s.terms.const_array(sort, item)` | the array of `sort` with every item `item` |
| `s.terms.bv(value, width)`, `s.terms.bits("0101")`, `s.terms.boolean(b)` | literals |
| `s.terms.make(name, indices, args)` | SMT-LIB's function `name` (`"and"`, `"bvadd"`, `"extract"` with indices `[7, 4]`, ...) on `args`, sorts checked: `SmtError!Term` |
| `s.terms.bound(name, width)`, `s.terms.forall(k, body)` | a variable for a quantifier, and `(forall ((k S)) body)`: `SmtError!Term` |
| `s.terms.text(t)` | the term as SMT-LIB text |
| `s.add(t)` | asserts the Bool term `t` |
| `s.check()`, `s.check_assuming(ts)` | an `Answer`, as for the SAT core |
| `s.check_proofs()` | before the first check: an `unsat` whose proof is refused is an error, no answer |
| `s.push()`, `s.pop(n)` | open and close scopes of assertions |
| `s.set_simplify(on)` | whether checks simplify first (the default) |
| `s.value(t)` | after `Sat`: a `Value` (`Bool(b)`, `Bits(bits)`, or `Array(sort, default, keys, items)`; `v.text()` as SMT-LIB writes it) |
| `smt.script.run(text)` | runs an SMT-LIB v2 script, answering each command as a solver would (`sat`, values, models, `(error "line L column C: ...")`) |

The script subset: `set-logic`, `set-option`, `set-info`,
`declare-const`, `declare-fun` and `define-fun` without arguments, `define-const`,
`assert`, `check-sat`, `check-sat-assuming`, `get-value`, `get-model`,
`push`, `pop`, `reset`, `reset-assertions`, `echo`, `exit` (options
`:produce-models`, `:global-declarations`, `:timeout MS`: each check's
search may take `MS` milliseconds, then answers `unknown`; and `:rlimit
N`: each check may take `N` conflicts of the SAT core, or the work so
many are in a circuit of usual size, then answers `unknown`, the same
answer on every machine, unlike a time; and
`:unknown-limit N`: after `N` checks that answered `unknown`, the rest
answer it without a search; and `:check-proofs true`, before the first
check: each `unsat` is [checked](#std-smt.proofs)); terms with `let`
and `!` (`:named`), every QF_BV operation and SMT-LIB 2.7's overflow
predicates (`bvnego`, `bvuaddo`, `bvsaddo`, `bvumulo`, `bvsmulo`,
`bvusubo`, `bvssubo`, `bvsdivo`); arrays (QF_ABV): sorts
`(Array (_ BitVec n) S)` with `S` Bool or a bit-vector, `select`,
`store`, `((as const S) v)`, and `=` of arrays; quantifiers (logics BV
and ABV): `forall` and `exists` over Bool and bit-vector variables
(`:pattern`s read and not needed).
Anything else is an error that names it.

Bit-vector terms are solved by bit-blasting: each bit is a SAT variable
and each operation a circuit over its arguments' bits, with SMT-LIB's
meaning at every width (`bvudiv` by zero is all ones, `bvurem` by zero
is the dividend, the signed forms follow from them). An order
(`bvult`, `bvsle`, ...) is a chain of one gate a bit, the borrow of the
difference, and no difference is made; a carry is one gate too. Values of terms
that were never asserted are computed from the model's constants.

Before each check the assertions are simplified at the word level:
constants folded, neutral and absorbing arguments dropped, terms put in
normal forms (shifts, extensions and multiplications by powers of two
become wires), and a constant that an assertion makes equal to a term
(`(= x (bvadd y #x01))`) is replaced by that term everywhere; its value
in the model is the term's. Equal circuits are built once.
`s.set_simplify(false)` blasts the assertions as written.

Arrays are solved by lemmas on demand (Bitwuzla's way): a `select`
reads through `store`s, constant arrays and `ite`s by cases, down to a
declared array, where each read is fresh bits. A model is then checked:
two reads of one array at indexes of one value must give one item, and
an equality of arrays held true must hold at every index read or
stored at, and at the indexes nobody read (a declared array equal to a
constant one takes its item there); each lemma it breaks is added and
the search goes on. An equality held false has an index where the two
arrays differ. The value of an array is the items read, over its
default (zeros unless an equality chose another):
`(store ((as const (Array (_ BitVec 8) (_ BitVec 8))) #x00) #x03 #x05)`.

Quantifiers are instantiated. A `forall` held false fails at a fresh
constant. A `forall` held true is instantiated at each index of its
variable's sort that an array is read at, round after round as instances
read new indexes (E-matching on the reads, for the bounded quantifiers
over arrays `mete prove` writes: `(forall ((k S)) (=> (and (bvsle lo k)
(bvslt k hi)) c))`, or `bvule` and `bvult`). A `sat` is then checked:
each `forall` held true must hold at every value of its range in the
model (the bounded form's `lo..hi`, or every value of a variable of at
most 12 bits); a value where it fails is the next instance. A range of
more than 4096 values, a wider variable with no range, or more than 64
rounds or 10 000 instances in one check give `unknown`. Each check
makes its own instances: those of an earlier check do not weigh on a
later one. An `unsat` is never wrong (instances are consequences), nor
a `sat` (it was checked).

```mete
const smt := @import("std").smt

fn main() {
	print(smt.script.run("(declare-const p Bool)(declare-const q Bool)(assert (xor p q))(assert p)(check-sat)(get-value (q))"))
	// sat
	// ((q false))
}
```

Factoring 143 with bit-vectors:

```mete
const smt := @import("std").smt

fn main() {
	print(smt.script.run(`
		(declare-const x (_ BitVec 8))
		(declare-const y (_ BitVec 8))
		(assert (= (bvmul x y) #x8f))
		(assert (bvugt y x))
		(assert (bvugt x #x01))
		(assert (bvult y #x10))
		(check-sat)
		(get-value (x y))
	`))
	// sat
	// ((x #x0b) (y #x0d))
}
```

## Checked proofs {#std-smt.proofs}

A `sat` can be tried: its model makes the formula true. An `unsat` cannot,
so with `check_proofs` the solver gives a reason for each step to it: with
each clause it learns, the clauses it follows from, in the order in which
they follow (LRAT). A checker of its own (`proof.mete`, a hundred lines
that search for nothing and share no code with the solver) goes through
each step as it is made. A step that does not follow is refused, and no
`unsat` of that solver is given after it. `mete prove` always asks for it;
it takes about a tenth more time and a sixth more memory.

It covers the search. How terms become clauses (rewriting, bit-blasting,
the lemmas of arrays, the instances of quantifiers) is not checked.

```mete
const smt := @import("std").smt

fn main() {
	let mut s := smt.SatSolver.new()
	s.check_proofs()
	let a := s.var()
	let b := s.var()
	let _ := s.add_clause([a.pos(), b.pos()])
	let _ := s.add_clause([a.pos(), b.neg()])
	print(s.solve_assuming([a.neg()]) == smt.Answer.Unsat) // true
	print(s.proof_error() == "") // true
}
```

## Example {#std-smt.example}

```mete
const smt := @import("std").smt

fn main() {
	let mut s := smt.SatSolver.new()
	let a := s.var()
	let b := s.var()
	let c := s.var()
	let _ := s.add_clause([a.neg(), b.pos()])      // a implies b
	let _ := s.add_clause([b.neg(), c.pos()])      // b implies c
	print(s.solve_assuming([a.pos(), c.neg()]))    // Answer.Unsat
	print(len(s.core()))                           // 2
	print(s.solve_assuming([a.pos()]))             // Answer.Sat
	print(s.value(c.pos()))                        // true
}
```

## How it works {#std-smt.design}

Conflict-driven clause learning as MiniSat 2.2 does it: two watched
literals with a blocker, first-UIP learning with recursive minimization,
VSIDS decisions with phase saving, and solving under assumptions with
the final conflict as the core. Learned clauses are rated by their LBD
(Glucose): the search restarts when recent LBDs rise above the average,
and every few thousand conflicts three quarters of those no conflict used
lately are dropped, the highest LBD first (those of LBD 2 or less stay),
and the good ones are made shorter (vivification). A long search takes
turns with a mode of few restarts, which goes back to the longest
assignment without a conflict: that one finds models. Local search
(ProbSAT) now and then gives it another place to start from. A division
brings the facts that follow from it (`x / y <= x`, a smaller dividend has
no greater quotient), so that they need no search.
