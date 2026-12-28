# Make a library for C and Python {#howto-library}

`export fn` makes a function others can call:

```mete
export fn add(a: i64, b: i64) -> i64 {
	a + b
}

fn main() {
	print(add(2, 40))                           // 42
}
```

```text
$ mete build --lib --python calc.mete
$ ls
calc.h  calc.mete  calc.py  libcalc.a  libcalc.dylib
$ python3 -c 'import calc; print(calc.add(2, 40))'
42
$ cc main.c libcalc.a -o main
```

Numbers, `bool`, pointers and `extern struct`s may cross; a `str` goes as
a pointer and a length. On Linux the shared library is `libcalc.so`. A
panic in the library ends the whole program. More:
[exporting a library](#c.export).
