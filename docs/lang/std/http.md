# std.http {#std-http}

`std.http` is an HTTP server with routes and middleware, and a client. A
handler is a plain function from a request to a response; each connection
has its own task, so a handler just does its work and returns. `mete doc
std.http` lists every item.

```mete {.skip}
const http := @import("std").http

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/", fn(_req: http.Request) -> http.Response {
		http.Response.text("hello")
	})
	app.get("/users/:id", fn(req: http.Request) -> http.Response {
		http.Response.text("user {req.param("id") else ""}")
	})
	try http.serve("127.0.0.1:8080", app)
}
```

And a request:

```mete {.skip}
const http := @import("std").http

fn main() -> ! {
	let reply := try http.get("https://example.com/")
	print(reply.code)
	print(try reply.text())
}
```

## Asking {#std-http.client}

`http.get(url)`, `http.post(url, body, content_type)` and
`http.post_json(url, value)` are for one request. For headers, limits or
the other methods make a `http.Client`; it is a value of settings and may
be used for any number of requests.

```mete
const std := @import("std")
const http := std.http
const json := std.encoding.json

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/users/:id", fn(req: http.Request) -> http.Response {
		http.Response.json_text("\{\"id\": {req.param("id") else "0"}, \"name\": \"Ali\"\}")
	})
	app.post("/users", fn(req: http.Request) -> http.Response {
		http.Response.text(req.text() else "").status(http.status.CREATED)
	})
	let server := try http.Server.listen("127.0.0.1:0", app, http.ServerOptions{})
	let base := "http://127.0.0.1:{server.port()}"
	std.task.spawn(fn() { server.run() })

	let mut client := http.Client.new().with_header("Accept-Language", "uz")
	client.timeout = std.time.Duration.secs(5)
	let reply := try client.get("{base}/users/7")
	print(reply.code)                           // 200
	print(reply.content_type())                 // application/json
	print((try reply.json()).get_str("name"))   // Ali

	let made := try client.post_json("{base}/users", json.Value.Str("Vali"))
	print(made.code)                            // 201
	print(made.text())                          // "Vali"
	print((try client.get("{base}/nothing")).code)      // 404
}
```

An answer of 404 or 500 is an answer, not an error: look at `reply.code`
or `reply.ok()` (2xx). Redirects are followed, and compressed bodies
unpacked.

| Setting of `Client` | |
|---|---|
| `with_header(name, value)`, `with_bearer(token)`, `with_basic_auth(user, password)` | sent with every request |
| `connect_timeout` | 10 seconds |
| `timeout` | how long the server may be silent: 30 seconds |
| `max_body` | the largest answer taken: 64 MiB |
| `max_redirects`, `follow_redirects` | 10, on |
| `versions` | HTTP/3, HTTP/2 or HTTP/1.1: [below](#std-http.versions) |

`client.send(method, url, headers, body)` is the general form, and
`client.post_form`, `client.post_multipart` send forms. A body too large
to hold comes in pieces from `client.open(...)`: `reply.next()` until it
gives `none`.

### Connections {#std-http.connections also=http.Connections}

A client made by `http.Client.new()` keeps its connections: the next
request to the same scheme, host and port goes out on one that is open
already, without the handshake of TLS (and a new one to a TLS server it
knows comes [without the certificate's work](#std-tls.resumption)). So make one client and use it for
everything; a copy of it, in another task too, shares its connections.

```mete
const std := @import("std")
const http := std.http

fn main() -> ! {
	let mut app := http.App.new()
	// The address a request came from is another for each connection.
	app.get("/", fn(req: http.Request) -> http.Response { http.Response.text(req.remote) })
	let server := try http.Server.listen("127.0.0.1:0", app, http.ServerOptions{})
	let url := "http://127.0.0.1:{server.port()}/"
	std.task.spawn(fn() { server.run() })

	let client := http.Client.new()
	let first := try (try client.get(url)).text()
	let second := try (try client.get(url)).text()
	print(first == second)                      // true
	client.close_idle()
	print(first == try (try client.get(url)).text())    // false

	print(first == try (try http.get(url)).text())      // false
}
```

| Written | Connections |
|---|---|
| `http.Client.new()` | kept |
| `http.get`, `http.post`, `http.post_json` | one for each request |
| `http.Client{max_body: 1000}` | one for each request; with `connections: http.Connections.new()` they are kept |

| Setting of `Client` | |
|---|---|
| `max_idle`, `max_idle_per_host` | how many that nobody uses are kept: 100 in all, 16 to one place; 0 keeps none |
| `idle_timeout` | how long: 30 seconds |
| `client.close_idle()` | closes them now |

These are limits on idle connections, not on requests: a hundred tasks that
ask at once over HTTP/1.1 have a hundred connections, and sixteen of them
stay. A header
`Connection: close` closes that request's own. A reply of `client.open`
gives its connection back when `next()` has given `none`; one left in the
middle closes it.

### HTTP/1.1, HTTP/2, HTTP/3 {#std-http.versions also=http.Versions}

Client and server speak the first two, and there is nothing to do for it: over
`https://` HTTP/2 is taken when both sides have it. HTTP/3 has [a part of its
own](#std-http.http3). `reply.version` and
`req.major` say which it was. Everything else is the same: the methods, the errors, `client.open`.

Over HTTP/2 the requests of all tasks to one server share one connection,
so a hundred at once cost one handshake; past the number the server takes
at once another is opened, up to `max_idle_per_host`, then they wait.

| `client.versions` | `https://` | `http://` |
|---|---|---|
| `http.Versions.Best`, the default | HTTP/2, or HTTP/1.1 when the server has no other; HTTP/3 with a server that says it has it | HTTP/1.1 |
| `http.Versions.Tcp` | as `Best`, never HTTP/3 | HTTP/1.1 |
| `http.Versions.Http1` | HTTP/1.1 | HTTP/1.1 |
| `http.Versions.Http2` | HTTP/2, else `Tls` | HTTP/2 from the first byte, for a server known to speak it |
| `http.Versions.Http3` | HTTP/3 at once, for a server known to speak it; needs a client that keeps connections | `Unsupported` |

```mete
const http := @import("std").http

fn main() {
	let mut client := http.Client.new()
	client.versions = http.Versions.Http1       // for a server whose HTTP/2 is broken
	print(client.versions == http.Versions.Best)    // false
}
```

A server does so with a certificate ([HTTPS](#std-http.https)); browsers
speak HTTP/2 only over TLS, and over `http://` this server speaks HTTP/1.1
only. The handlers are the same. What is different:

| Over HTTP/2 | |
|---|---|
| requests of one connection | side by side, each handler in a task of its own; `max_streams` at once, one more is refused and the client asks again |
| `req.major`, `req.minor` | 2, 0 |
| names of headers | in lower case on the wire; `req.header("X-Name")` finds them in any |
| `Connection`, `Keep-Alive`, `Transfer-Encoding` of an answer | left out: HTTP/2 has no place for them |
| the text beside the code (`Not Found`) | is not sent |
| a stream (`Response.stream`, `events`) | goes out as the client makes room; one that makes none for `stall_timeout` is cut, the others go on |
| a client that leaves one answer | its connection lives; `w.open()` is false after the next write |
| a handler that panics while it streams | that answer is cut off, so that the client does not take it for whole |
| request bodies | gathered together they take no more room than 8 of `max_body`; the next ones wait |
| WebSocket | needs HTTP/1.1; browsers open a connection of its own for it, by themselves |

A request that a server says it did not begin (it closes, or has too many)
is sent again, a `POST` too, three times in all.

A value put into a URL is encoded:
`"{base}/search?q={http.url.encode_component(text)}"`.

## Routes and requests {#std-http.server}

| Pattern | Takes |
|---|---|
| `/users/me` | that path |
| `/users/:id` | one segment, `req.param("id")` |
| `/files/*path` | the rest, `req.param("path")` is `a/b.txt` |

A fixed text wins over a parameter, a parameter over the rest, whatever
the order they were added in. `app.get`, `post`, `put`, `patch`,
`delete`, `any`.

| Of the request | |
|---|---|
| `req.param("id")`, `req.param_i64("id")` | from the path; `none` when it is not a number |
| `req.query_value("page")` | from `?page=2` |
| `req.header("Accept")`, `req.cookie("name")` | an optional |
| `req.text()`, `req.json()`, `req.form()`, `req.multipart()` | the body: text, JSON, an HTML form, a form with files; `req.body` the bytes |
| `req.client_ip`, `req.host()`, `req.is_secure()` | who asks and how |

| Response | |
|---|---|
| `http.Response.text(s)`, `.html(s)`, `.json(value)`, `.json_text(s)`, `.bytes(data, type)` | with their media type |
| `http.Response.redirect("/login")` | 302 |
| `http.Response.problem(400, title, detail)` | an error as JSON |
| `http.Response.new(http.status.NO_CONTENT)` | no body |
| `.status(code)`, `.header(name, value)`, `.cookie(http.Cookie{…})` | added to any of them |

A handler takes JSON into a struct and gives one back. A test calls the
app with no socket, through `http.testing.Client`:

```mete
const std := @import("std")
const http := std.http
const json := std.encoding.json

struct User {
	id: i64
	name: str
}

fn create(req: http.Request) -> http.Response {
	let user := json.decode[User](req.text() else "") else |e| {
		return http.Response.problem(400, "bad user", "{e}")
	}
	http.Response.json_text(json.stringify(user)).status(http.status.CREATED)
}

fn show(req: http.Request) -> http.Response {
	let id := req.param_i64("id") else {
		return http.Response.text("the id is a number").status(400)
	}
	http.Response.json_text(json.stringify(User{id: id, name: "Ali"}))
}

fn build() -> http.App {
	let mut app := http.App.new()
	app.post("/users", create)
	app.get("/users/:id", show)
	app
}

fn main() {
	let mut c := http.testing.Client.new(build())
	let shown := c.get("/users/7")
	print(shown.code)                           // 200
	print(http.testing.text(shown))             // {"id":7,"name":"Ali"}
	print(c.get("/users/x").code)               // 400
	print(c.get("/nothing").code)               // 404
	print(c.delete("/users/7").code)            // 405
	print(c.post("/users", "\{\"id\": 1, \"name\": \"Vali\"\}", "application/json").code)     // 201
	print(c.post("/users", "\{", "application/json").code)    // 400
}
```

What handlers share (a database, a cache, a counter) is captured by
their closures; as requests run at the same time it must be made for
sharing: a `task.Shared[task.Mutex[T]]`, a `task.Atomic`
([concurrency](#concurrency)).

## Middleware {#std-http.middleware}

A middleware is a function around the handlers: it may answer itself,
change the request, or change the answer. `app.use` puts it around every
route; `app.group(prefix)` makes a part of the paths with middleware of
its own, which `app.mount` puts in.

```mete
const http := @import("std").http

fn main() {
	let mut app := http.App.new()
	app.use(fn(req: mut http.Request, next: http.Next) -> http.Response {
		let res := next(req)
		res.header("X-Seen", req.path)
	})
	let mut api := app.group("/api")
	api.use(http.middleware.bearer_auth(fn(token: str) -> bool { token == "secret" }))
	api.get("/me", fn(_req: http.Request) -> http.Response { http.Response.text("me") })
	app.mount(api)

	let mut c := http.testing.Client.new(app)
	let res := c.get("/api/me")
	print(res.code)                             // 401
	print(res.headers.get("X-Seen"))            // /api/me
}
```

| `http.middleware.` | Does |
|---|---|
| `logger(sink)`, `access_log(logger)`, `request_id()` | a line a request; an id for each |
| `cors(options)`, `csrf(options)`, `secure_headers()`, `hsts(…)`, `redirect_https()` | what a browser needs |
| `basic_auth(realm, check)`, `bearer_auth(check)`, `api_key(name, check)`, `session(options)` | who asks |
| `rate_limit(options)`, `body_limit(n)`, `require_json()` | limits; the first gives each client `burst` tokens that come back at `per_second`, and without one 429 with `Retry-After`: at most `burst + 10 * per_second` requests in ten seconds |
| `compress(options)`, `etag()`, `cache_control(value)` | less to send |

## Files, streams, WebSocket {#std-http.more}

- A folder of files: `app.handle(http.Method.Get, "/static/*path",
  http.files.serve_dir("public", http.files.StaticOptions{}))`. Ranges,
  `ETag` and `304` come with it, and no path leads out of the folder.
- An answer written as it is made: `http.Response.stream("text/csv",
  fn(w: mut http.BodyWriter) { w.write_str("a,b\n") })`.
- Server-sent events: `http.Response.events(run)` with
  `http.Events.send(w, data)`.
- WebSocket: `http.websocket.upgrade(req, options, run)` in a handler,
  `http.websocket.connect(url, options)` in a client: `ws://`, or `wss://`
  over TLS (`ws.Options.roots` for a certificate of your own).

```mete
const std := @import("std")
const http := std.http
const ws := http.websocket

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/ws", fn(req: http.Request) -> http.Response {
		ws.upgrade(req, ws.Options{}, fn(conn: mut ws.Conn) {
			while true {
				let message := conn.read() else { break }
				match message {
					Text(text) => conn.send_text("echo {text}") else { break }
					Binary(_) => {}
					Close(_, _) => break
				}
			}
		})
	})
	let server := try http.Server.listen("127.0.0.1:0", app, http.ServerOptions{})
	let port := server.port()
	std.task.spawn(fn() { server.run() })

	let mut conn := try ws.connect("ws://127.0.0.1:{port}/ws", ws.Options{})
	try conn.send_text("hi")
	print(conn.read())                          // Message.Text(text: "echo hi")
	try conn.close(1000, "bye")
}
```

## Running a server {#std-http.run}

`http.serve(addr, app)` serves until the program ends.
`http.Server.listen(addr, app, options)` gives a `Server` first:
`server.port()`, `server.run()` in a task, `server.stop()` to end after
the requests that have begun: `run` returns when they are answered, or after
`stop_timeout`. A `Server` is a handle: `server.clone()` is the
same server, for the task that runs it.

```mete
const std := @import("std")
const http := std.http
const os := std.os

fn hello(_req: http.Request) -> http.Response {
	http.Response.text("salom")
}

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/", hello)
	let server := try http.Server.listen("127.0.0.1:0", app, http.ServerOptions{})
	let running := server.clone()
	let task := std.task.spawn(fn() { running.run() })

	// Until Ctrl+C or `kill`.
	let mut signals := try os.notify([os.Signal.Int, os.Signal.Term])
	try os.raise(os.Signal.Term)                // here: as if somebody did
	let _signal := signals.recv()
	server.stop()
	try task.join()
	print("stopped")                            // stopped
}
```

| `http.ServerOptions` | Default |
|---|---|
| `limits.max_body` | 1 MiB; more is answered 413 |
| `limits.max_head`, `limits.max_headers` | 16 KiB, 100; more is 431 |
| `max_connections` | 10 000; more get 503 (over TLS: closed without a word) |
| `http3` | off: HTTP/3 too, at the same port of UDP ([HTTP/3](#std-http.http3)) |
| `max_streams` | 100: requests at once on one HTTP/2 or HTTP/3 connection; 0: neither |
| `tls`, `handshake_timeout` | none: plain HTTP; 10 s for the handshake ([HTTPS](#std-http.https)) |
| `head_timeout`, `stall_timeout`, `idle_timeout` | 10 s for the head of a request, 30 s of silence in a body, 60 s between requests (over HTTP/2 and HTTP/3: with none open) |
| `stop_timeout` | 30 s: how long `run` waits, after `stop`, for the requests that have begun; an idle connection or a WebSocket is not waited for |
| `trusted_proxies` | none: the proxies whose word on the client's address is taken |

Choosing the limits: of one HTTP/2 connection the server may hold
`max_streams` answers that nobody takes and 8 bodies of `max_body`. With the
defaults that is 8 MiB of bodies, and 100 MB of answers when each has 1 MB;
lower `max_streams`, or give large answers as files or streams. What the
server withstands by itself: [attacks](#security.http2).

A server behind a proxy lists it in `trusted_proxies`. Build with
`--release`; the `server` profile ([profiles](#profiles)) suits many
connections.

## HTTPS {#std-http.https}

With `tls` in its options a server answers `https://`; the app is the same.
`tls.Identity.load(cert, key)` reads the two PEM files a certificate
authority gives; here one is made on the spot, for a test:

```mete
const std := @import("std")
const http := std.http
const tls := std.tls

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/", fn(req: http.Request) -> http.Response {
		http.Response.text("{req.scheme}, secure: {req.is_secure()}")
	})

	// Outside a test: `try tls.Identity.load("site.crt", "site.key")`.
	let me := try tls.Identity.self_signed(["localhost"])
	let roots := me.pool()
	let ids := tls.Identities.new([me])
	let options := http.ServerOptions{tls: tls.ServerConfig{identities: ids}}
	let server := try http.Server.listen("127.0.0.1:0", app, options)
	let port := server.port()
	std.task.spawn(fn() { server.run() })

	let mut client := http.Client.new()
	client.roots = roots                        // only for a certificate of our own
	let reply := try client.get("https://localhost:{port}/")
	print(try reply.text())                     // https, secure: true
}
```

- Several sites are several certificates in `Identities`
  ([names](#std-tls.names)); a renewed one goes in with `ids.replace`, no
  restart ([renewal](#std-tls.renew)).
- Plain HTTP on port 80 is a second server, whose app sends everybody over:
  `app.use(http.middleware.redirect_https())`. If the HTTPS server is not on
  443, name its port: `redirect_https(port: 8443)`.
- `http.middleware.hsts(…)` tells browsers to use only `https://` from then
  on. Turn it on when HTTPS works.
- A request in plain HTTP to the HTTPS port is answered 400, with a line that
  says so.
- The handshake runs in the connection's own task: a client that stops in the
  middle holds up nobody, and is dropped after `handshake_timeout`.
- `server.stop()` ends connections that wait for a request with TLS's goodbye;
  over HTTP/2 and HTTP/3 it says that no more are taken, and answers those that have begun.
- HTTP/2 comes with it ([versions](#std-http.versions)).
- Behind a proxy `req.scheme` is what `X-Forwarded-Proto` says, if the proxy is
  in `trusted_proxies`; without that header, what this connection is.

## HTTP/3 {#std-http.http3 also=http.ServerOptions.http3,http.h3}

HTTP/3 is HTTP over [QUIC](#std-quic): UDP in place of TCP. A lost packet
holds up only the request it belongs to, a connection is there after one
round trip, and it goes on when a phone moves from Wi-Fi to the mobile
network. On a good line it is no faster than HTTP/2, and costs the server
more work for each byte. Turn it on when your users have bad networks.

```mete
const std := @import("std")
const http := std.http
const tls := std.tls

fn main() -> ! {
	let mut app := http.App.new()
	app.get("/", fn(req: http.Request) -> http.Response {
		http.Response.text("HTTP/{req.major}")
	})
	let me := try tls.Identity.self_signed(["localhost"])
	let options := http.ServerOptions{
		tls: tls.ServerConfig{identities: tls.Identities.new([me.clone()])},
		http3: true,
	}
	let server := try http.Server.listen("127.0.0.1:0", app, options)
	let port := server.port()
	std.task.spawn(fn() { server.run() })

	let mut client := http.Client.new()
	client.roots = me.pool()                    // only for a certificate of our own
	client.versions = http.Versions.Http3       // at once, without asking over TCP first
	let reply := try client.get("https://localhost:{port}/")
	print(reply.version)                        // HTTP/3
	print(try reply.text())                     // HTTP/3
}
```

**A server** needs `tls`, and the port open for UDP as for TCP, in the
firewall and in the container (`443/udp`). It goes on answering HTTP/1.1 and
HTTP/2, and tells their clients of HTTP/3 with the header `Alt-Svc`. A browser
comes by it next time, and only when it trusts the certificate: one of your own
is not enough. The handlers, the limits and `server.stop()` are the same.
`req.remote` is where the client was when its connection began.

**A client** needs nothing. It keeps what a server has said with its
connections; the next request goes by the old way while a connection of HTTP/3
is made beside it, and those after go over that. So it takes a
`http.Client.new()`: `http.get` keeps nothing from one call to the next, and
stays with HTTP/2.

| Case | What happens |
|---|---|
| the network lets no UDP through | requests go by HTTP/2 and wait for nothing; the server is asked again after 5 minutes, then ever more seldom |
| UDP stops coming through later | the requests under way fail with `Timeout`; the next go by HTTP/2 |
| HTTP/3 is not wanted | `client.versions = http.Versions.Tcp` |
| a proxy or a load balancer in front of the server | it has to speak HTTP/3 itself, or pass UDP on; behind one that does neither leave `http3` off |

`http.h3` is HTTP/3 below requests, as `http.h2` is HTTP/2: `h3.Connection`
and `h3.Stream` have the methods of [theirs](#std-http.h2-connection) and give
the same errors; `h3.frame` and `h3.qpack` are the bytes.

## The pieces of HTTP/2 {#std-http.h2 also=http.h2}

`http.h2` is HTTP/2 below requests and handlers, for a protocol of your
own over it. For pages and APIs you do not need it. `h2.Connection` is a
connection, either side of it ([below](#std-http.h2-connection)); it is made
of parts that turn bytes into values and back and open no connection:

| Part | Does |
|---|---|
| `h2.frame` | `Head.of` and `parse` read a frame, `put_data`, `put_headers`, `put_settings` … add one to a buffer |
| `h2.hpack` | `Encoder` and `Decoder` of header blocks: one of each for a connection, the blocks in the order they were sent |
| `h2.fields` | `request`, `reply` make the list of fields to send; `read_request`, `read_reply`, `read_trailers` check the one that came |
| `h2.errors` | the numbers of errors, their names |

```mete
const http := @import("std").http
const h2 := http.h2

fn main() -> ! {
	// One side: a request as a header block in a frame, stream 1.
	let mut extra := http.Headers.new()
	extra.add("Accept", "text/plain")
	let mut encoder := h2.hpack.Encoder.new()
	let mut block: [..]u8
	encoder.encode(h2.fields.request("GET", "https", "example.com", "/a", extra), block)
	let mut wire: [..]u8
	h2.frame.put_headers(wire, 1, block, true, h2.frame.LEAST_FRAME)

	// The other side.
	let mut decoder := h2.hpack.Decoder.new()
	let head := h2.frame.Head.of(wire)
	try head.check(h2.frame.LEAST_FRAME)
	match try h2.frame.parse(head, wire[h2.frame.HEAD..]) {
		Headers(id, came, _, _) => {
			let req := try h2.fields.read_request(id, (try decoder.decode(came)).headers)
			print("{id} {req.method} {req.authority}{req.path}")    // 1 GET example.com/a
			print(req.fields.get("accept"))                         // text/plain
		}
		_ => {}
	}
}
```

A mistake of the other side is an `h2.H2Error`: `Connection(code, why)`
ends the connection (GOAWAY), `Stream(id, code, why)` one stream
(RST_STREAM); `h2.describe(e)` is its message.

| Case | What happens |
|---|---|
| a frame longer than you allow | `head.check(max)` refuses it before its payload is waited for |
| a small block that unpacks to a very long list | `Decoder.new(max_list: …)`, 64 KiB: past it `Block.too_large` is true and nothing more is held; the connection goes on, refuse the request |
| `Connection`, `Transfer-Encoding`, `Upgrade` | left out of what you send; refused in what comes |
| a name in capitals, a line break in a value, `Host` that is not `:authority` | refused: a message two servers read differently is how requests are smuggled |
| `authorization`, `cookie`, `sensitive: true` | sent so that no table on the way keeps them |
| a value that is not UTF-8 | its odd bytes become U+FFFD |

## An HTTP/2 connection {#std-http.h2-connection also=http.h2.Connection,http.h2.Stream}

`h2.Connection.client(wire, options)` and `.server(wire, options)` begin
HTTP/2 on a socket. It carries many exchanges at once, each an `h2.Stream`:
a request and its reply, each a header block, a body and fields after it.

```mete
const std := @import("std")
const h2 := std.http.h2
const net := std.net
const none_more := std.http.Headers.new

// Answers one stream: the body back, and its length after it.
fn answer(s: h2.Stream) -> ! {
	let body := try s.read_all(1000)
	try s.send(h2.fields.reply(200, none_more()), body: body)
	let mut after := none_more()
	after.set("x-length", "{len(body)}")
	try s.send(h2.fields.trailers(after), end: true)
}

fn main() -> ! {
	let l := try net.listen("127.0.0.1:0")
	let near := try net.connect("127.0.0.1:{l.port()}")
	let far := l.accept() else return

	let server := h2.Connection.server(h2.Wire.Plain(far), h2.Options{})
	std.task.spawn(fn() {
		while true {
			let s := server.accept() else break    // none: the connection ended
			std.task.spawn(fn() {
				answer(s) else {}
				s.close()
			})
		}
	})

	let client := h2.Connection.client(h2.Wire.Plain(near), h2.Options{})
	let s := try client.open(h2.fields.request("POST", "http", "here", "/", none_more()))
	try s.write("hello".bytes(), end: true)
	print((try s.reply()).code)                         // 200
	print(len(try s.read_all(1000)))                    // 5
	print((try s.trailers()).get("x-length"))           // 5
	s.close()
	client.close()
}
```

| Of a connection | |
|---|---|
| `open(list, body:, end:)` | the client's: a new stream with its request, and the first of the body in the same write; `stall:` is this stream's own; waits while the other side has as many open as it takes |
| `accept()` | the server's: the next stream the client opened; `none` when the connection ended |
| `active()`, `free()` | how many streams are open; how many more `open` would open without waiting |
| `drain()` | takes no new streams, lets the open ones finish, then closes; it does not wait |
| `close()` | ends it now |
| `is_open()`, `idle_for()` | whether it takes new streams, now or later; how long none has been open |
| `is_closed()`, `why()`, `peer()` | whether and why it ended; the other side's address |

| Of a stream | |
|---|---|
| `connection()` | the connection it is on |
| `request()` / `reply()` | what the other side began with; `reply` waits for it |
| `read()` | the next piece of the body, `none` at its end; `read_all(max)` the rest of it |
| `trailers()` | the fields after the body, waiting for its end |
| `send(list, body:, end:)`, `write(data, end:)` | a header block; more of the body. `end`: nothing more follows |
| `close()` | done with it: always call it. The other side is told if it still sends |
| `reset(code)` | gives it up, with a number of `h2.errors` |
| `set_deadline(at)`, `is_open()` | the latest its waits may end; whether the other side still wants it |

Both are handles: a copy is the same connection, and any task may use it. A
connection has a task of its own that reads it, so `close` it. Over TLS the
wire is `h2.Wire.Secure(conn.into_duplex())`, with `alpn: ["h2"]` in
`tls.Config`.

A stream fails with an `h2.StreamError`: `Refused` (the other side never
began on it: ask again on another connection), `Reset(code)`, `Timeout`,
`Broken(why)` (what came is no HTTP message), `TooLarge` (more than
`read_all` was to take) and `Gone(why)` (the connection
ended); `h2.connection.describe(e)` is its message.

| Of `h2.Options` | Default | Past it |
|---|---|---|
| `max_streams` | 250 | one more stream of a client is refused; it may ask again |
| `window` | 1 MiB | what is held of a body nobody reads: the other side stops sending on this stream, the others go on |
| `connection_window` | 16 MiB | the same of all streams together: then all wait, so it should be several `window`s |
| `max_header_list` | 64 KiB | that stream is refused; a packed block far larger ends the connection |
| `stall` | 30 s | `Timeout` for a task that waits for the other side |
| `idle`, `head` | none | of a server: a client with no stream open, and one whose header block does not come to its end: the connection ends |
| `ping_after`, `ping_timeout` | 30 s, 15 s | with streams open and nothing heard, the other side is asked, then given up |
| `max_resets` | 500, a tenth back a second | streams given up or spoiled: the connection ends (`ENHANCE_YOUR_CALM`) |
| `max_empty` | 1000, a tenth back a second | frames that carry nothing: the same |

## Errors {#std-http.errors}

A request fails with a `http.ClientError`; `http.client.describe(e)` is
its message.

| Error | When |
|---|---|
| `Connect(addr)` | nobody answered at the address, or the name has none |
| `Timeout` | `connect_timeout` or `timeout` ran out |
| `Failed(what)` | the connection broke on the way |
| `Tls(why)` | the certificate is not trusted, the server has no TLS 1.3, or no HTTP/2 where only that was asked for |
| `BadUrl(why)`, `Unsupported(what)` | the text is no URL; its scheme is not `http` or `https` |
| `BadResponse(why)` | what came is not HTTP, or not the JSON or the text asked for |
| `TooManyRedirects`, `BodyTooLarge` | a limit of the client |

In a server the framework answers its own errors, 404, 405, 413 and the
like, as text; `app.on_error` gives them your form. It takes an
`http.ErrorHandler`:
`fn(req: http.Request, code: i64, detail: str) -> http.Response { … }`.

```mete
const http := @import("std").http

fn why(url: str) -> str {
	let reply := http.get(url) else |e| {
		return http.client.describe(e)
	}
	"{reply.code}"
}

fn main() {
	print(why("http://127.0.0.1:1/"))           // cannot connect to 127.0.0.1:1
	print(why("ftp://example.com/"))            // not supported: the scheme ftp (only http and https)
}
```

## Edge cases {#std-http.edges}

| Case | What happens |
|---|---|
| a handler panics | that request is answered 500, the server goes on; in `http.testing` the panic ends the test |
| `/users/7/` when only `/users/7` has a route | 308 to the one that exists |
| a known path with another method | 405 with `Allow`; `HEAD` and `OPTIONS` are answered for you |
| `?a=1&a=2` | `query_value` is the first; `req.query.get_all("a")` both |
| `%2F` and `%20` in a parameter | decoded in `req.param` |
| a server closes a kept connection just as a request goes out on it | sent once more on a new one, if no byte of an answer came and the method may be repeated (`GET`, `HEAD`, `PUT`, `DELETE`, `OPTIONS`); a `POST` or a `PATCH` is `Failed`: the server may have acted on it |
| a server sends more than its answer | the answer is given, the connection closed |
| a client that leaves in the middle of a stream | writes do nothing from then on; `w.open()` is false: stop the work |
| a body past `max_body`, or a chunk that says it is | 413, the handler is not called |
| a line break in a header's value | sent as a space: an answer cannot be split |
| two routes with the same method and pattern | a panic at the start of the program |
| `req.json()` of a body that is not JSON | `BodyError.BadJson(why)`: answer 400 |

## Not here {#std-http.not}

| Looked for | Is |
|---|---|
| `requests.get(url, params=…)` | the query in the URL, `http.url.encode_component` for its values |
| `fetch`, `axios`, `reqwest` | `http.get(url)`, `http.Client` |
| `raise_for_status()` | `if not reply.ok()` |
| Express's `req.body`, `res.send`, `res.status(…).json(…)` | `req.json()`; the handler returns a `http.Response` |
| `async fn` handlers | plain functions: each connection has its own task |
| HTTP/2 in the server | on by itself over TLS ([versions](#std-http.versions)); without TLS: `http.h2`, a connection of your own |
| HTTP/3 | spoken: a client by itself, a server with `http3: true` ([HTTP/3](#std-http.http3)); no server push, no 0-RTT |
| templates for pages | build the text, `std.text.escape_html` for what users wrote |
| a request from a web page (WASM) | `std.web.http` |
