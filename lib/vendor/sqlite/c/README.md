# SQLite 3.51.0 amalgamation

`sqlite3.c` and `sqlite3.h` from `sqlite-amalgamation-3510000.zip`
(https://www.sqlite.org/download.html), unchanged. SQLite is in the
public domain (https://www.sqlite.org/copyright.html).

The package compiles `sqlite3.c` with every program that imports
`vendor/sqlite` (`[c] sources` of `../mete.toml`), and
bindgen reads this `sqlite3.h`. To update: replace both files with a
newer amalgamation and run `mete bind lib/vendor/sqlite`.
