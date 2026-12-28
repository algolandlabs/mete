# The docs folder {#docs-format}

Everything Mete says about itself lives here, as Markdown: a person reads
it, an AI reads it as it is, `mete doc` searches it, and a book can be
made from it. Any project may have such a folder; `mete doc` treats them all
alike.

## Layout {#docs-layout}

A topic a file, in English:

    docs/
      README.md            this file: the format
      guide.md             the language, short and exact (`mete guide`)
      book.toml            the order of the book, and its parts
      start/…, tutorial/…  the first program, then a course page by page
      howto/…              a page a task
      lang/…               the language: lang/types/int.md, lang/ownership.md
      std/…                the standard library, beyond its `///` comments
      errors/E0062.md      a diagnostic code a file (`mete explain E0062`)
      design/…             decisions and why

A project names its folder in `mete.toml`; without the table, `docs/` is
used when it exists:

    [docs]
    path = "docs"

## Ids {#docs-ids}

A section is found by its id, written after its heading:

    ## Whole numbers {#int32}

- An id is letters, digits, `-`, `_` and `.`; it begins with a letter.
- Ids are written, never made from the heading's words: a heading may be
  reworded, its id stays, and what points at it keeps working.
- A heading without an id is not an entry: `mete doc` does not list it.
- An id is unique in its docs folder. Ids are local to a package: a
  project and its dependencies may both have `#pattern`; `mete doc
  '#pattern'` looks in the project first, `mete doc shapes#pattern` names
  the package.
- Other names for the same entry: `{#int32 also=i32,int}` (Pandoc's `key=value`).

## Links {#docs-links}

Sections link by id, whatever file they are in: `[moves](#ownership-move)`;
another package's: `[patterns](shapes#pattern)`. Links to files and to the
web are written as usual. A link to an id that does not exist is an error
of `mete doc --check`.

## Code {#docs-code}

A block marked `mete` is checked by `mete doc --test [PATH…]` (the docs folder when no path is given, Markdown pages and the `///`
comments of `.mete` files otherwise). The block as written runs (a block
without `main` is a script) and:

- `print(x)  // value`: the program prints the line `value`; the comment
  may also stand alone on the line after the `print`. The promised lines
  come in that order; other lines may come between.
- `// CODE  // ERROR: why`: CODE put back does not compile, and an error
  points at its line. `// WARNING: why`: it compiles with a warning
  there. `// PANIC: why`: it compiles and panics when run.

`{.skip}` after the language leaves a block unchecked, `{.fragment}`
has it parsed only, `{.continue}` appends it to the block before. A
failure is reported by the block's place: `lang/types/arrays.md#slice.get:1`
(its section's id, its number there), or `FILE:LINE` in a `///` comment.

## The book {#docs-book}

`book.toml` lists the files in the order of the book, and names its parts:

    title = "The Mete Language"
    chapters = [
        { part = "Getting started" },
        "start/install.md",
        "start/first.md",
        { part = "The language" },
        "lang/variables.md",
    ]

Every `.md` file but `README.md` files is in it once: a file left out, or
listed and missing, is an error of `mete doc --check`. So is a part without
pages. Parts may be left out.

`mete doc` without a name prints the contents in this order; with parts, the
pages of each.

The order is that of a reader who begins at the first page: what a page needs
comes before it, what most programs use before what few do. Parts of the
language and of the library stand under what they are for, not by the
alphabet; a reader who has a name asks `mete doc NAME`.

## What to read first {#docs-first}

A page that builds on others says so in the line under its heading:

    # Memory {#memory}

    Level: intermediate. Read first: [structs](#structs), [arrays](#arrays).

The levels are `beginner`, `intermediate` and `advanced`. `mete doc --check`
looks that every section named there comes earlier in the book.

## Checking {#docs-check}

    mete doc --check          # this project's docs
    mete doc --check DIR      # a folder

It reports, with file and line: an id written twice, an id that is not
well formed, a link to an id that is not there, a file missing from
`book.toml` or listed twice, a listed file that does not exist, a page that
comes before one it says to [read first](#docs-first). Exit
status 1 when it found any.

## A package's page {#docs-package}

A package of the standard library has a page, `lang/std/<package>.md`, and
the `///` comments of its items. The two do not say the same thing twice:

- The **page** is for one who has a task. It opens with what the package is
  for in two or three sentences and one program that uses it. Then, a
  section each:
  1. the tasks, most common first, each a block that runs and shows its
     output (`{#std-io.lines}`: read a file line by line);
  2. **Edge cases** (`{#std-io.edges}`): what happens at the ends, as a
     table or short blocks: an empty input, one item, the last line without
     a line break, a key that is missing, a number past the type;
  3. **Errors** (`{#std-io.errors}`): each error of the package, when it
     comes, and what a program usually does about it;
  4. **By system** (`{#std-fs.windows}`), when it differs on one;
  5. **Not here** (`{#std-io.not}`): what a reader looks for in this
     package and finds elsewhere or nowhere, with what to write.
- A **`///` comment** is for one who has the item's name. It says what the
  item does, what it returns at the ends and when it fails, in words a user
  reads; nothing of how it is built (that is a `//` comment). It has no
  example: every example is in a page, where `mete doc --test` runs it and
  a reader finds it by its task.
- The page names the items it uses; `mete doc std.io` lists them all. A
  page does not list every item.
- The section ids begin with `std-<package>`.

Neither a page nor a `///` comment names a task, a bug's number, a date
or who decided: they say how Mete is, not how it came to be. That history
is in the commits.

A page is done when a reader with the task finds the block to start from,
and no block's output is a surprise to one who read the words above it.
