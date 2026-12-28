# Known weaknesses {#security}

The [CWE Top 25](https://cwe.mitre.org/top25/) of 2026 and the
[OWASP Top 10](https://owasp.org/Top10/2025/) of 2025, one by one: who stops
each of them in a program written in Mete. A weakness nobody stops is said
too. This page is no promise that a program is safe.

| Who | Means |
|---|---|
| **language** | does not compile, or panics at run time |
| **std** | the library refuses it |
| **you** | nothing stops it: the last column says what to do |

Every "language" and "std" is tested. *Attacks* in the table says that the test
is a program that tries it.

The language's part ends where low-level code begins: raw pointers (`*T`),
`@checks(false)`, `= undefined` and C libraries can break every line marked
"language". `mete lint --deny lowlevel` refuses pointers and `@checks(false)`
in a package.

## CWE Top 25 {#security.cwe}

| # | CWE | What | Who | How |
|--:|---|---|---|---|
| 1 | 79 | HTML made of a visitor's text | you | `text.escape_html` (*attacks*) for text and quoted attributes; nothing escapes what `Response.html` is given; `mete audit` looks (`html.injection`) |
| 2 | 78 | a shell's line made of outside text | std | `os.Command` asks no shell, an argument stays one argument (*attacks*); you, if the program started is `sh -c`: `mete audit` looks (`command.injection`) |
| 3 | 89 | SQL made of outside text | you | std has no SQL: a query's parameters, never `"... {x}"` |
| 4 | 306 | no login asked where it matters | you | a middleware over the group of routes |
| 5 | 284 | access wrongly given | you | a test for each rule: another person's id must be refused |
| 6 | 94 | outside text run as code | language | there is no `eval`; code is known when the program is built |
| 7 | 22 | a path that leaves its folder | std, you | `http.files` (*attacks*) and `archive.extract_*` refuse it; `fs.*` opens what it is told: `path.is_local` first; `mete audit` looks (`path.traversal`) |
| 8 | 502 | an object made of outside bytes | language | a decoder fills the type it is given and runs none of its code; whether the values make sense is yours |
| 9 | 416 | memory used after it was freed | language | E0064, moves; for `mem.alloc` and raw pointers `mete audit` looks (`memory.freed`) |
| 10 | 862 | no check of who may | you | as 5 |
| 11 | 20 | input not checked | you | types turn away the wrong shape, not the wrong value; `@requires` says what a function needs |
| 12 | 787 | writing outside a buffer | language | a panic |
| 13 | 918 | the server asks an address a visitor chose | you | a list of hosts; `net`'s `is_private` and `is_loopback` on the address; `mete audit` looks (`url.request`) |
| 14 | 287 | who somebody is, wrongly found | you | `crypto.password`, `http.session`, `regenerate_session` after a login |
| 15 | 434 | a dangerous file uploaded | std, you | `Part.safe_filename` (*attacks*); which kinds are taken, and where they lie, is yours |
| 16 | 122 | heap overflow | language | as 12 |
| 17 | 288 | a way round the login | you | as 4: the check on the group, not on each route |
| 18 | 269 | more rights than needed | you | the account the program runs under |
| 19 | 121 | stack overflow of a buffer | language | as 12 |
| 20 | 125 | reading outside a buffer | language | as 12 |
| 21 | 200 | a secret shown | std, you | a panic's text is not sent to a client (*attacks*); a TLS server's key is in no error or `print` (`tls.Identity`): keep its file readable by the program alone; what you log and answer is yours; `mete audit` looks for keys and tokens in logs (`secret.logged`) |
| 22 | 863 | the check is there, and wrong | you | as 5 |
| 23 | 693 | a protection missing or turned off | std, you | certificates are checked unless `insecure_skip_verify` is set |
| 24 | 77 | a command made of outside text | std | as 2 |
| 25 | 98 | PHP's `include` of a chosen file | language | `@import` takes a name written in the code |

## OWASP Top 10 {#security.owasp}

| # | What | Who | How |
|---|---|---|---|
| A01 | access | you | rows 4, 5, 10, 13, 22; a redirect to an address a visitor gave (CWE-601) is not stopped either: `http.url.is_local`, and `mete audit` looks (`redirect.open`); `http.csrf` for forms |
| A02 | settings | you | `secure: true` for the cookies of `http.session` and `http.csrf` when the site is on HTTPS: it is off unless you say so |
| A03 | the supply chain | std, you | mete.lock keeps the SHA-256 of a package's contents and a change is told (`a_moved_tag_and_changed_contents_are_said`); no script of a package is run. Nobody tells you yet that a package has a known weakness |
| A04 | cryptography | std, you | `std.crypto` has the right ones; it has MD5 and SHA-1 too, for old formats: not for passwords or signatures. `std.rand` is not for keys: `crypto.random`; `mete audit` looks (`random.weak`, `secret.compared`, `hash.weak`) |
| A05 | injection | std, you | rows 1, 2, 3; line ends in headers, redirects and cookies are taken out (*attacks*) |
| A06 | design | you | limits on tries, on amounts, on what one person may take |
| A07 | who somebody is | you | row 14; a signed cookie that was changed is refused (*attacks*) |
| A08 | data that was changed | std, you | A03; `http.signed` and `crypto.hmac_verify` for your own data |
| A09 | logs and alarms | you | `std.log`; what is worth waking somebody is yours |
| A10 | errors badly met | language, std | an error cannot be left out by mistake (E0077), `none` is not a value (E0021); a handler's panic is a 500 and the server goes on (*attacks*) |

## Reading what others send {#security.readers}

Running out of stack or memory cannot be caught: it ends the whole program,
a server with it. The readers of std have limits for that (*attacks*):

| Reader | Limit |
|---|---|
| `http` | `ServerOptions.limits`; two lengths, or a length with chunks, are refused (CWE-444); the size of a chunk is looked at before room is made for it; in `http.h2` a frame's length, a header list (`max_list`), a table's size, and `h2.Options`: streams at once, unread bytes, streams given up at once (CVE-2023-44487), empty frames, answers nobody reads |
| `json` | 128 deep, `ParseOptions.max_depth` |
| `toml` | 128 deep, the parts of a dotted key counted |
| `xml` | 512 deep; a document's own entities are not read (CWE-611, CWE-776) |
| `regex` | groups 250 deep, a limit on size; time grows with the text only (CWE-1333) |
| `compress` | the size you give, `max_size` |
| `svg` | a million copies by `<use>`, patterns and clips |

A function of your own that calls itself for each level of its input needs
such a limit too.

## Attacks on an HTTP/2 server {#security.http2}

What `http.Server` does by itself, over TLS. While each of these attacks goes
on, other clients are answered. "Ends the connection" is a GOAWAY with
ENHANCE_YOUR_CALM.

| Attack | What the server does |
|---|---|
| streams opened and given up at once (rapid reset, CVE-2023-44487) | 500 at a stretch, 50 more a second; then ends the connection |
| streams the server is made to give up (CVE-2025-8671) | the same count |
| a header block without an end (CONTINUATION, CVE-2024-27316) | ends the connection past the size a head may have, or past `head_timeout` |
| empty frames, settings (CVE-2019-9515, 9518) | 1000 at a stretch; then ends the connection |
| PING (CVE-2019-9512) | answered; ends the connection when 64 KiB of answers wait for a reader |
| the order of streams changed (CVE-2019-9513) | not kept, so it costs nothing |
| a large answer asked for and not read, or a byte at a time (CVE-2019-9511, 9517) | the answer is given up when less than 1400 bytes were taken in `stall_timeout` |
| a few bytes that unpack to a long header list | what is over the limit is not kept; the stream is given up, and counts as above |
| bodies announced and not sent | `stall_timeout`: 408 |
| a request that would be two behind another server (CWE-444): line ends, `Transfer-Encoding`, `Connection`, a second `Host`, a `Content-Length` that is not the body's | that request is refused |

## Attacks on an HTTP/3 server {#security.http3}

What `http.Server` does with `http3: true`, besides the counts above, which are
the same. "Ends the connection" is a CONNECTION_CLOSE with the number the
standards give the mistake.

| Attack | What the server does |
|---|---|
| hellos from made-up addresses, to have the answers sent there (amplification) | no more than three times what came, until the address is proven |
| a flood of hellos that are never followed up | past 100 of them each new client has to come again with a token first; past `max_connections` it is turned away |
| ACKs of packets that were never sent | ends the connection |
| a stream sent as pieces with holes | past 1000 holes ends the connection; no more is held than the window |
| connection ids given and taken back without end (CVE-2024-22189) | past 32 that wait to be told ends the connection |
| a connection's packets sent again from another address, to take it over | the new address is asked; without an answer the server goes back |
| path challenges without end | 8 at a time are answered, the others forgotten |
| requests opened and given up at once (rapid reset) | 500 at a stretch, 50 more a second; then ends the connection |
| a few bytes that unpack to a long header list (QPACK) | what is over the limit is not kept; the request is given up, and counts as above |
| requests that wait for entries of the table that never come | 16 at most, for `head_timeout` |
| empty and unknown frames | 1000 at a stretch; then ends the connection |
| answers asked for and not read | 256 KiB of each are held; given up after `stall_timeout` |

## What stays yours {#security.http-yours}

- An answer made whole (`Response.text`, `json`, `bytes`) is in memory until it
  is taken: `max_streams` of them for each connection. Give large ones as a file
  or a `Response.stream`, which hold a piece at a time.
- Many connections: `max_connections`, and a limit for each address
  (`http.middleware.rate_limit`) or in front of the server.
- The work of a handler: a request that was given up has begun, and its handler
  runs to its end.
