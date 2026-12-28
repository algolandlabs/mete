# khan, the back end {#khan}

khan makes the machine code: it takes the program after all checks and gives
an object file, which the [linker](#ld) makes a program of. It is part of the
compiler: `mete build` needs no other tool, and there is no other back end.

```text
$ mete dump khan --release a.mete
```

prints what khan is given: the functions of the program, each as blocks of
simple instructions on numbers, addresses and vectors. In `--release` khan
optimizes them; in `--dev` it only translates, fast.

`METE_TIMINGS=1 mete build` says how long it took, `mete build --stats` also
how much code came of which part of the program. The targets are in
[the back end](#build-test.backend).

The same source gives the same bytes, on every machine that builds it.
