# std.quic {#std-quic}

`std.quic` is QUIC, version 1: connections over UDP, always encrypted,
with many streams each. HTTP/3 goes over it. A stream that lost a packet
holds up only itself, where TCP holds up everything on the connection. For
a protocol of your own between programs of yours it is TLS over TCP with
the streams built in; for HTTP take [std.http](#std-http). `mete doc
std.quic` lists every item.

```mete
const std := @import("std")
const quic := std.quic
const task := std.task
const tls := std.tls

fn serve(listener: quic.Listener) {
	for conn in listener {
		task.spawn(fn() {
			for stream in conn {
				task.spawn(fn() { answer(stream) else {} })
			}
		})
	}
}

fn answer(stream: quic.Stream) -> quic.StreamError! {
	let name := try stream.read_all(1000)
	try stream.write_all("salom, ".bytes())
	try stream.write_all(name)
	try stream.finish()
}

fn main() -> ! {
	// A certificate of our own; a real server loads one (`tls.Identity.load`).
	let me := try tls.Identity.self_signed(["localhost"])
	let listener := try quic.listen("127.0.0.1:0", tls.ServerConfig{identities: tls.Identities.new([me.clone()]), alpn: ["hello"]})
	task.spawn(fn() { serve(listener) })

	let config := tls.Config{roots: me.pool(), alpn: ["hello"]}
	let conn := try quic.connect("127.0.0.1:{listener.port()}", "localhost", config)
	let stream := try conn.open()
	try stream.write_all("dunyo".bytes())
	try stream.finish()
	print(try std.unicode.utf8.from_bytes(try stream.read_all(1000)))    // salom, dunyo
	conn.close()
}
```

Both sides must name the protocol they speak (`alpn`): without one that
both have, there is no connection. Certificates are those of
[std.tls](#std-tls).

## Connections {#std-quic.conn}

| Call | Does |
|---|---|
| `quic.listen(addr, config)` | a `Listener`; `for conn in listener` takes its connections, `listener.accept()` one |
| `quic.connect(addr, name, config)` | a `Conn`; checks that the certificate is `name`'s; gives up after `limit` (10 seconds) |
| `conn.open()`, `conn.open_uni()` | a new stream, both ways or one way; waits while the other side has as many open as it takes |
| `for stream in conn`, `conn.accept()` | the streams the other side opens |
| `conn.close(code: 0, why: "")` | ends it at once and tells the other side both |
| `conn.wait_ended()` | waits for the end, and says how it came |
| `listener.close()` | takes no more connections; those there are go on |
| `listener.wait_closed(limit)` | waits until the last of them has gone and the port is free |
| `conn.move_on()` | a client's: goes on from a new socket ([below](#std-quic.move)) |

A `Conn` and a `Listener` are handles: copies are the same connection, and
any number of tasks may use it at once.

## Streams {#std-quic.stream}

A stream is bytes in order, as a TCP connection is. It costs nothing to
open: one for each question and its answer is the ordinary way.

| Call | Does |
|---|---|
| `stream.read(buf)` | waits for at least one byte; how many came, 0 at the end |
| `stream.read_all(max)` | everything to the end; `TooLong` past `max` bytes |
| `stream.write_all(data)` | all of `data`; waits while the other side is slow |
| `stream.finish()` | "I send no more"; reading goes on |
| `stream.wait_delivered()` | waits until the other side has everything |
| `stream.reset(code)` | gives up writing: the other side's reads fail |
| `stream.stop(code)` | gives up reading: the other side's writes fail |
| `stream.set_timeout(d)` | how long each read and write may wait |

A `Stream` is let go with its last handle. What was not ended with
`finish` is given up then, so the other side never takes half a message
for a whole one:

```mete
const std := @import("std")
const quic := std.quic
const tls := std.tls

fn main() -> ! {
	let me := try tls.Identity.self_signed(["localhost"])
	let listener := try quic.listen("127.0.0.1:0", tls.ServerConfig{identities: tls.Identities.new([me.clone()]), alpn: ["t"]})
	let conn := try quic.connect("127.0.0.1:{listener.port()}", "localhost", tls.Config{roots: me.pool(), alpn: ["t"]})
	let there := listener.accept() else return
	{
		let stream := try conn.open_uni()
		try stream.write_all("half a mess".bytes())
	}
	let stream := there.accept() else return
	print(stream.read_all(1000))    // StreamError.Reset(code: 0)
	conn.close()
}
```

## A connection that moves {#std-quic.move}

A connection is not tied to an address. When a client's changes, because a
phone leaves the Wi-Fi or a router forgets it, the connection and its
streams go on, and the program notices nothing but a short wait:

- A server follows a client that comes from another address. Until the client
  has answered there, no more than three times what came is sent, and when it
  does not answer the server goes back to the address before. So nobody takes a
  connection away by sending copies of its packets.
- A client that hears nothing any more, or is told by the system that the
  network is gone, tries again from a new socket by itself. A program that
  knows of the change sooner calls `conn.move_on()`; it is `false` when the
  server wants none of it.

```mete
const std := @import("std")
const quic := std.quic
const tls := std.tls

fn main() -> ! {
	let me := try tls.Identity.self_signed(["localhost"])
	let listener := try quic.listen("127.0.0.1:0", tls.ServerConfig{identities: tls.Identities.new([me.clone()]), alpn: ["t"]})
	let conn := try quic.connect("127.0.0.1:{listener.port()}", "localhost", tls.Config{roots: me.pool(), alpn: ["t"]})
	let there := listener.accept() else return
	let stream := try conn.open_uni()
	try stream.write_all("before".bytes())
	print(conn.move_on())                       // true
	try stream.write_all(", after".bytes())
	try stream.finish()
	let came := there.accept() else return
	print(try std.unicode.utf8.from_bytes(try came.read_all(100)))    // before, after
	conn.close()
}
```

## How fast {#std-quic.speed}

There is nothing to set. How much is under way at once is found by CUBIC, as
TCP does on most systems, and it is sent at an even pace and not in bursts,
which a short queue on the way would drop. Datagrams begin with 1200 bytes,
which every network carries, and grow up to 1452 where larger ones get
through. On one line QUIC takes more of the processor than TCP: each datagram
is a call to the system.

One stream is as fast as its window allows: `window` bytes for a round trip.
For large transfers over a long line raise `window` at the side that reads,
and `held` at the side that writes.

## Limits {#std-quic.limits}

`quic.Options` (of a connection) and `quic.ServerOptions` say how much one
side lets the other do:

| Field | Default | Is |
|---|---|---|
| `idle_ms` | 30000 | how long a connection may be silent before it ends; 0: for ever |
| `window`, `connection_window` | 1 MiB, 16 MiB | bytes held for a slow reader, on one stream and on all |
| `held` | 1 MiB | bytes of a writer held on one stream until they are there; then `write_all` waits |
| `ping_ms` | 0 | while streams are open and nothing is heard for so long, the other side is asked whether it is there; 0: never |
| `streams`, `uni_streams` | 100 | how many the other side may have open at once |
| `ServerOptions.most` | 0 | how many connections there may be; 0: any number |
| `ServerOptions.trusting` | 100 | with this many clients not known to be where they say, new ones are asked to come again first (a Retry): a flood from made-up addresses costs little |

## Edge cases {#std-quic.edges}

| When | Then |
|---|---|
| a stream is opened and nothing written | the other side does not hear of it: `accept` waits for the first bytes, or the end |
| `conn.close()` right after `finish()` | what is still on its way is lost; `wait_delivered()` first |
| the connection ends with bytes unread | they can still be read, then `Gone` |
| the client's address changes | the connection goes on ([moving](#std-quic.move)) |
| the other side disappears | reads wait until `idle_ms` has passed, then `Gone` |
| the program ends without `close` | the other side learns of it when `idle_ms` has passed |
| `read` with an empty buffer | 0, without waiting |

## Errors {#std-quic.errors}

| Error | When | What to do |
|---|---|---|
| `ConnectError.Net(e)` | the address, the name, the socket | as in [std.net](#std-net) |
| `ConnectError.Refused(end)` | the certificate, no protocol in common, a server that is full, nobody there | `end.describe()` says which |
| `ConnectError.TimedOut` | no answer within `limit`: often a network that lets no UDP through | fall back to TCP |
| `StreamError.Reset(code)` | the other side gave up writing | the code is your protocol's |
| `StreamError.Stopped(code)` | the other side reads no more | stop writing |
| `StreamError.Closed` | written after `finish`, or read or written the way the stream does not go | a mistake of the program |
| `StreamError.TimedOut` | the timeout set passed | try again, or `reset` |
| `StreamError.Gone` | the connection has ended | `conn.ended()` says how |

## Not here {#std-quic.not}

| Looked for | Instead |
|---|---|
| data with the first packet (0-RTT) | not done: whoever records it can send it again |
| datagrams inside a connection (RFC 9221) | not done; `net.UdpSocket` for datagrams alone |
| QUIC without sockets, as a machine of bytes | `quic.connection.Connection`: datagrams and the time in, datagrams out |
