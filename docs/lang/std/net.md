# std.net {#std-net}

`std.net` is the network below HTTP: TCP and UDP sockets, Unix sockets,
addresses, names (DNS). Reads and writes wait only the task they are in,
so a connection a task is the ordinary way to write a server; there is no
async and no callback. For HTTP take [std.http](#std-http). `mete doc
std.net` lists every item.

```mete
const std := @import("std")
const net := std.net
const task := std.task

fn serve(listener: net.Listener) {
	for conn in listener {
		task.spawn(fn() { echo(conn) else {} })
	}
}

fn echo(conn: net.Conn) -> net.NetError! {
	let mut buf: [4096]u8
	while true {
		let n := try conn.read(buf[..])
		if n == 0 {
			return
		}
		try conn.write(buf[..n])
	}
}

fn main() -> ! {
	let listener := try net.listen("127.0.0.1:0")
	let addr := "127.0.0.1:{listener.port()}"
	task.spawn(fn() { serve(listener) })

	let conn := try net.connect(addr)
	try conn.write("salom".bytes())
	let mut buf: [64]u8
	let n := try conn.read(buf[..])
	print(try std.unicode.utf8.from_bytes(buf[..n]))    // salom
}
```

An address is a text, `host:port`: `"example.com:80"`, `"[::1]:80"`. To
listen, `"0.0.0.0:8080"` is every interface, `"127.0.0.1:8080"` this
machine only, and port 0 a free one that `listener.port()` tells.

## TCP {#std-net.tcp}

| Call | Does |
|---|---|
| `net.listen(addr)` | a `Listener`; `for conn in listener` takes its connections, `listener.accept()` one |
| `net.connect(addr)` | a `Conn`; a name is looked up and each of its addresses tried |
| `net.connect_timeout(addr, limit)` | the same, `TimedOut` after `limit` |
| `conn.read(buf)` | waits for at least one byte; how many came, 0 when the other side has ended |
| `conn.readable()` | whether a read would not wait: bytes, the end or an error are there; asks without waiting |
| `conn.writable()` | whether a write of a kilobyte would not wait |
| `conn.write(data)` | all of `data` |
| `conn.shutdown_write()` | "I send no more"; reading goes on |
| `conn.close()` | ends the connection |

TCP is a stream of bytes, not of messages: what one `write` sent may come
in two reads, and two writes in one. Read until what you expect is whole:
a line, a length first and then that many bytes. `std.io` does it for any
`io.Reader`; a `Conn` has errors of its own, so a few lines make it one:

```mete
const std := @import("std")
const net := std.net
const io := std.io
const task := std.task

struct Input {
	conn: net.Conn

	pub fn read(mut self, buf: []mut u8) -> io.IoError!i64 {
		self.conn.read(buf) else { return io.IoError.BrokenPipe(0) }
	}
}

fn main() -> ! {
	let listener := try net.listen("127.0.0.1:0")
	let port := listener.port()
	let server := task.spawn(fn() -> [..]str {
		let mut got: [..]str
		let conn := listener.accept() else { return got }
		let input := io.buf_reader(Input{conn: conn})
		for line in io.lines(input) {
			got.append(line)
		}
		got
	})
	let conn := try net.connect("127.0.0.1:{port}")
	try conn.write("HELLO a\r\nQU".bytes())
	try conn.write("IT\r\n".bytes())
	conn.close()
	print(try server.join())                    // ["HELLO a", "QUIT"]
}
```

## Waiting no longer than {#std-net.timeouts}

Without a limit a read waits for ever. A server sets one on every
connection, or a client that sends nothing holds a task.

| Call | Limit |
|---|---|
| `conn.set_timeout(d)` | each read and each write, `d` at most; `set_read_timeout`, `set_write_timeout` for one |
| `conn.set_deadline(at)` | everything until the moment `at`, however many reads |
| `listener.set_accept_timeout(d)` | `accept` gives `none` after `d` |

A limit that passes is `NetError.TimedOut`; the connection is still open.
`Duration.zero()` takes a limit off.

```mete
const std := @import("std")
const net := std.net

fn main() -> ! {
	let listener := try net.listen("127.0.0.1:0")
	let conn := try net.connect("127.0.0.1:{listener.port()}")
	conn.set_read_timeout(std.time.Duration.millis(20))
	let mut buf: [16]u8
	print(conn.read(buf[..]))                   // NetError.TimedOut
}
```

## UDP {#std-net.udp}

One datagram a call: what was sent in one piece comes in one piece, or
not at all.

```mete
const std := @import("std")
const net := std.net

fn main() -> ! {
	let a := try net.UdpSocket.bind("127.0.0.1:0")
	let b := try net.UdpSocket.bind("127.0.0.1:0")
	try a.send_to_str("salom dunyo".bytes(), "127.0.0.1:{b.port()}")
	let mut buf: [64]u8
	let n, from := try b.recv_from(buf[..])
	print(try std.unicode.utf8.from_bytes(buf[..n]))    // salom dunyo
	try b.send_to("ok".bytes(), from)
	print((try a.recv_from(buf[..])).0)         // 2
}
```

A datagram longer than the buffer is cut; `recv_from_full` says so
(`truncated`). `socket.connect(addr)` fixes the other side, then `send`
and `recv` need no address. Broadcast and multicast have their calls
(`set_broadcast`, `join_multicast_v4`).

## Addresses and names {#std-net.addr}

```mete
const net := @import("std").net

fn main() -> ! {
	let ip := try net.IpAddr.parse("192.168.1.20")
	print(ip.is_private())                      // true
	let home := try net.IpNet.parse("192.168.1.0/24")
	print(home.contains(ip))                    // true
	print(try net.SocketAddr.parse("[::1]:80")) // [::1]:80
	print(len(try net.lookup_host("localhost")) > 0)    // true
}
```

`net.lookup_host(name)` gives the addresses of a name, `net.lookup_addr`
the names of an address; `lookup_mx`, `lookup_txt`, `lookup_srv`,
`lookup_cname` ask for the other records. They read the system's
configuration and hosts file; a `net.Resolver` asks servers of your own.
`net.interfaces()` lists this machine's network interfaces.

## Unix sockets {#std-net.unix}

`net.UnixListener`, `net.UnixConn` and `net.UnixDatagram` are the same
between programs of one machine, by a path in the place of an address.
`conn.peer_cred()` tells who is at the other end.

## Errors {#std-net.errors}

| `net.NetError` | When | Usually |
|---|---|---|
| `CannotListen(addr)` | the port is taken, needs rights (below 1024), is not this machine's, or the text is no `host:port` | say so and exit |
| `CannotConnect(addr)` | nobody listens there, the name has no address, or the text is no `host:port` | try again later, or tell the user |
| `TimedOut` | a limit passed | close, or try again |
| `ReadFailed`, `WriteFailed` | the connection broke, or was closed here | close: this one is over |
| `NotFound(name)` | a name with no address (`lookup_host`) | |
| `AddrInUse`, `AddrNotAvailable`, `PermissionDenied` | binding a UDP or a Unix socket | |
| `Refused`, `Unreachable`, `MessageTooLong`, `NotConnected` | sending a datagram | |
| `InvalidAddress(text, why)` | a text that is no address, a path too long for a Unix socket | |

The end of the other side is not an error: `read` gives 0.
`net.IpAddr.parse` and its like fail with `net.AddrError`, which says what
is wrong with the text.

```mete
const net := @import("std").net

fn main() -> ! {
	let taken := try net.listen("127.0.0.1:0")
	let addr := "127.0.0.1:{taken.port()}"
	match net.listen(addr) {
		ok(_) => print("free")
		CannotListen(_) => print("taken")       // taken
		err(e) => print("other: {e}")
	}
	match net.connect("127.0.0.1:1") {
		ok(_) => print("connected")
		err(e) => print(e)                      // NetError.CannotConnect(addr: "127.0.0.1:1")
	}
	print(net.IpAddr.parse("300.1.1.1"))        // AddrError.Invalid(text: "300.1.1.1", why: "`300` is not a number 0..255 (without leading zeros)")
}
```

## Edge cases {#std-net.edges}

| Case | What happens |
|---|---|
| the other side closes | `read` gives what is left, then 0; `write` may succeed once more, then `WriteFailed` |
| `conn` copied (`let b := conn`, into a closure) | the same connection; `close` ends it for every copy |
| the last copy goes away | the connection is closed |
| a read after `close()` | `ReadFailed` |
| `listener.close()` | a `for conn in listener` in another task ends |
| `"localhost"` without a port | `CannotConnect` |
| a name with IPv6 and IPv4 addresses | tried in turn, the first that answers |
| small writes | go out at once; `set_nodelay(false)` joins them |
| a peer that vanished without a word | nothing is noticed until a write or a time limit; `set_keepalive(d)` asks |

## By system {#std-net.systems}

Unix sockets are not on Windows, and abstract names (`@name`) are on
Linux only: `NetError` says so. A web page has no sockets: `std.web`.

## Not here {#std-net.not}

| Looked for | Is |
|---|---|
| `async`, `await`, an event loop, `select` on sockets | a task a connection: `task.spawn` ([concurrency](#concurrency)) |
| `socket.recv(1024)` that returns bytes | `conn.read(buf[..])` into your buffer, and how many |
| `readline`, `bufio.Scanner` | `io.lines` over it ([above](#std-net.tcp)) |
| HTTP, WebSocket | [std.http](#std-http) |
| TLS | [std.tls](#std-tls) |
| `gethostbyname`, `net.LookupHost` | `net.lookup_host(name)` |
| URLs | `std.http.Url` |
| ping, raw sockets | not in std |
