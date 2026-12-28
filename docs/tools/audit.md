# Looking for weaknesses {#audit}

`mete audit [FILE|FOLDER]` looks for known weaknesses in a program: a key in
the source, a certificate nobody checks, a hash that is broken. It checks the
program as `mete check` does first, and audits nothing in a program with
errors.

```sh
mete audit          # the project in this folder
mete audit app.mete
```

Which weaknesses the language and std stop by themselves, and which are left
to you, is told in [known weaknesses](../security.md#security).

## The report {#audit.report}

```text
[tls.unverified] Error: `app.main`: this TLS connection takes any certificate
    ╭─[ app.mete:16:48 ]
    │
 16 │     let c := std.tls.Config{insecure_skip_verify: true}
    ...
In packages this program uses (their code, not counted below):
  webview  lowlevel: 9 (engine_macos.mete:35, objc_macos.mete:51, 7 more)

audit: 15 rules run, 1 error, 0 warnings
not looked at: 1 C file (sqlite3.c)
```

- A finding has the id of its rule and the function it is in
  (`orders.Order.load`: the file, then the name); `mete doc '#audit.tls.unverified'` opens
  its section here.
- **Packages** the project depends on are looked at as far as the program
  reaches into them. What is found there is listed apart and is no error.
- The end says what no rule looked at: C files, and generic functions nothing
  in the program uses (they have no types yet; only their low-level code is
  told). `test` blocks and files the program does not import are never looked
  at.
- The report never says that a program is safe: only which rules ran.

The exit code is 1 when a rule of level error found something in the
project's own code, or when the program has errors; else 0.

## Accepted findings {#audit.accepted}

A finding that is no danger where it is, is looked at once and accepted, with
the reason:

```sh
mete audit --accept lowlevel fast.sum --reason "both indexes are asserted" --until 2027-06-01
mete audit --accepted     # what is accepted, and why
```

This writes an entry to `audit/accepted.toml`, a file to keep in Git; its
comments and order are yours:

```toml
[[accepted]]
rule = "lowlevel"
where = "fast.sum"
reason = "both indexes are asserted"
code = "9f2c51ab04d7e310"
until = "2027-06-01"
```

- `code` is a hash of the function. When its code changes, the finding is told
  again; comments and layout change nothing. So accept anew only after another
  look.
- `until` is the last day it holds (UTC); it may be left out.
- An entry accepts every finding of its rule in its function, and nothing
  else. There is no way to accept all at once.
- An entry without a reason, of a rule or a function that is not there is an
  error; one that no finding needs any more is a warning.

**A person looks at every change of this file.** A program, an AI among them,
that is asked to make the audit pass could write its way out here.

## The rules {#audit.rules}

| Rule | Level | CWE |
|---|---|---|
| [`secret.in-code`](#audit.secret.in-code) | error | 798 |
| [`tls.unverified`](#audit.tls.unverified) | error | 295 |
| [`hash.weak`](#audit.hash.weak) | warning | 328, 916 |
| [`cookie.insecure`](#audit.cookie.insecure) | warning | 614 |
| [`lowlevel`](#audit.lowlevel) | warning | 119 |
| [`memory.freed`](#audit.memory.freed) | error | 415, 416 |
| [`path.traversal`](#audit.path.traversal) | error | 22 |
| [`command.injection`](#audit.command.injection) | error | 77, 78 |
| [`html.injection`](#audit.html.injection) | error | 79 |
| [`redirect.open`](#audit.redirect.open) | warning | 601 |
| [`url.request`](#audit.url.request) | warning | 918 |
| [`resource.unbounded`](#audit.resource.unbounded) | warning | 770, 789 |
| [`secret.logged`](#audit.secret.logged) | warning | 532 |
| [`secret.compared`](#audit.secret.compared) | warning | 208 |
| [`random.weak`](#audit.random.weak) | error | 338 |

From `path.traversal` on they [follow data](#audit.data).

### `secret.in-code` {#audit.secret.in-code}

A secret written in the source is known to everybody who has the source, its
history, or the built program. Found are:

- string literals of a form that is known: a private key's PEM text, the
  tokens of AWS, GitHub, GitLab, Slack, Stripe, Google, Anthropic and OpenAI,
  a URL with a password (not of this computer);
- a literal given as the key of `http.signed`, of a session or CSRF
  middleware, or of a cipher of `std.crypto`.

A password of no known form is not found. Read secrets from the environment or
a file when the program starts, and make a new one in place of one that was in
a commit.

### `tls.unverified` {#audit.tls.unverified}

`insecure_skip_verify: true` in a `tls.Config` takes any certificate: whoever
is on the way between can answer in the server's place. For a certificate of
your own give it in `roots`.

### `hash.weak` {#audit.hash.weak}

MD5 or SHA-1 under an RSA signature (made or checked), or in `pbkdf2`. Two
texts with one such hash can be made, and both are quick to try passwords
with. Use `Algorithm.Sha256` for signatures and `crypto.password.hash` for
passwords. A checksum an old format asks for is not told of.

### `cookie.insecure` {#audit.cookie.insecure}

The cookie of `http.middleware.session` or `csrf` without `secure: true` is
sent over plain HTTP too, where others can read it. A value the program
decides when it runs (`secure: https`) is not told of.

### `lowlevel` {#audit.lowlevel}

A function where the compiler's checks of memory do not hold: raw pointers and
the low-level `@` builtins ([low-level control](../lang/lowlevel.md#lowlevel)),
`= undefined`, `mem.alloc` and `mem.free`, calls of C. It is a finding a function, not a place: it says
which code to read with care. `mete lint --deny lowlevel` forbids the first
two in a package.

`x.*` on a box, a `task.Shared` or the guard of a lock is safe and is not told.

### `memory.freed` {#audit.memory.freed}

Memory of `mem.alloc` that is used after `mem.free` gave it back, given back
twice, or returned though a `defer` gives it back. The compiler does not stop
it: such memory has no owner
([raw pointers](../lang/memory.md#memory.pointers)).

```mete
const mem := @import("std").mem

fn first() -> i64 {
	let b := mem.alloc(i64, 4)
	defer mem.free(b)          // right: after the last use, on every way out
	b[0] = 7
	// mem.free(b)             // told: `b[0]` is read after it, and the `defer` gives it back again
	b[0]
}

fn main() {
	print(first())             // 7
}
```

Parts of it (`b[1..]`) and addresses of its items are followed too, and a
function that gives back what it is given. It is told only where the memory is
given back on every way that leads there, so what is told is so. Not seen are a
`mem.free` under an `if`, one in a loop whose memory was made before the loop,
memory kept in a struct or used in a closure, and memory of an allocator
(`a.alloc`, `a.free`).

## Following data {#audit.data}

These rules follow a value from where it begins to where it must not come:
through variables, fields, calls, closures and tasks, also into packages and
std. The finding stands where the value comes, shows where it began, and
names what is between:

```text
[path.traversal] Error: `app.load`: a path from outside
    ...
Note: the way: `id`, then into `app.load`, then `name`, then `file`
```

**From outside** is what `std.http` gives a handler or a middleware of a
request (`target`, `path`, `query`, `headers`, `body`, `params`, and all that
is read of them), and what is read from a socket or a websocket. Arguments,
the environment, standard input, files, and the answers of other servers are
not: a program's own user gives them.

A value is clean of a danger after the check that is named with each rule,
and of every danger from outside when

- it is known to be one of yours: `==` with it, a `match` arm, `in` a map,
  `list.contains(value)`;
- it became a number, a digest or hex text.

### `path.traversal` {#audit.path.traversal}

A path from outside given to `std.fs` or to `http.files`: `../../etc/passwd`
leads out of the folder it is joined to. Clean after `path.is_local(name)`,
`path.has_prefix(p, root)` or `path.strip_prefix(p, root)`, and as
`path.base(name)` or `part.safe_filename()`. `fs.exists` and `fs.stat` are
not told of.

### `command.injection` {#audit.command.injection}

The name of a program from outside (`Command.new(name)`), or text from
outside in what a shell reads: `Command.new("sh").arg("-c").arg("convert {file}")`.
Without a shell each argument is one argument whatever is in it, and is not
told of. Only a shell started in one chain of calls is seen.

### `html.injection` {#audit.html.injection}

Text from outside in `Response.html`. Clean after `text.escape_html(value)`,
which is right for text and for attributes in quotes, not inside `<script>`
or for a link's address.

### `redirect.open` {#audit.redirect.open}

`Response.redirect` to an address from outside: a link to your site then
leads to another one. Clean after `http.url.is_local(next)`, when the text
itself begins with the place (`"/orders/{id}"`, `"https://a.com/{id}"`; not
`"/{id}"`: `//evil.com` is another site), and after `starts_with` of such a
beginning.

### `url.request` {#audit.url.request}

A request of this server (`http.get`, `http.Client`, `websocket.connect`,
`net.connect`) to an address from outside: it reaches what the sender
cannot. Clean when the text begins with the place as above, and when the host
is one of yours:

```mete
const http := @import("std").http

fn feed(at: str) -> ?str {
	let url := http.Url.parse(at) else return none
	if not ["a.example", "b.example"].contains(url.host) {
		return none
	}
	// The address that was looked at, not the text it was read from.
	url.to_string()
}

fn main() {
	print(feed("https://a.example/x") else "")		// https://a.example/x
	print(feed("http://localhost/x") else "no")		// no
}
```

### `resource.unbounded` {#audit.resource.unbounded}

A number from outside that says how much is allocated: `reserve`, `resize`,
`repeat`, `mem.uninit_array`, `crypto.random.bytes`. Clean after a comparison
with a limit, on its side (`if n > 1000 { return ... }`), `math.min` and
`math.clamp`.

### `secret.logged` {#audit.secret.logged}

A secret written with `std.log`, `print`, `io.eprintln` or in a panic's text.
Secrets are what std knows to be one: private keys as text or bytes, keys
made of a password or an exchange, `req.bearer()`, the password of
`req.basic_auth()`, a variable that the same function gives to
`crypto.password`; and `crypto.random.token` and `bytes`, but not in `print`,
since a tool that makes a key prints it. A digest of a secret is none.

### `secret.compared` {#audit.secret.compared}

`==` or `!=` of a secret (as above, and an HMAC's tag) with another value:
it ends at the first byte that differs, and the time tells how much was
right. Use `crypto.constant_time_eq`, or `crypto.hmac_verify`. A comparison
with a literal (`token == ""`) is not told of.

### `random.weak` {#audit.random.weak}

Something of `std.rand` as a key, a salt, a session's secret or the value of
a cookie: whoever sees some of its numbers knows the next. Make it with
`crypto.random`.

### What following data does not see {#audit.data.unseen}

No finding does not say that there is no such weakness. Not seen are:

- a choice made by the value: `if name == "a" { x = 1 }` tells of `name`, and
  `x` is not followed;
- C functions and function values that nothing in the program is known to be
  given to;
- code that runs when a value is destroyed, and after a caught panic;
- whether what a value is compared with is from outside itself;
- what a check looks at: `path.is_local` of another folder's path is one;
- what is left when a program passes its data on through too much of itself:
  after five million steps the rules stop, and the report ends with "not looked
  at to the end";
- handlers of a generic function nothing uses, and packages the program does
  not reach.

Told of without reason can be: another item of the same list or map, since
items are not told apart; one of several function values of one type; a part
deeper than six fields. Look, and [accept](#audit.accepted) it.
