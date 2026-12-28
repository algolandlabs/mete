# std.tls {#std-tls}

`std.tls` is TLS 1.3: an encrypted connection to a server whose
certificate is checked, or, on the other side,
[the server](#std-tls.server) that shows one. Most programs meet it through
[std.http](#std-http), where `https://` is all there is to write; this
package is for other protocols over TLS. `mete doc std.tls` lists every
item.

```mete {.skip}
const std := @import("std")
const tls := std.tls

fn main() -> ! {
	let mut conn := try tls.connect("example.com:443", "example.com", tls.Config{})
	defer conn.close()
	try conn.write_all("GET / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n".bytes())
	let mut buf: [4096]u8
	let n := try conn.read(buf[..])
	print(std.unicode.utf8.from_bytes_lossy(buf[..n]))
}
```

`tls.connect(addr, host, config)` takes the address to connect to and the
name the certificate must be for. `tls.client(tcp, host, config)` does the
same over a TCP connection that is open already (a protocol that begins in
clear and changes: `STARTTLS`).

| Call | Does |
|---|---|
| `conn.read(buf)` | waits for data; 0 when the server has ended |
| `conn.write_all(data)` | sends all of it |
| `conn.set_timeout(d)` | each read and write waits `d` at most |
| `conn.is_quiet()` | whether it is open and nothing waits to be read, asked without waiting: a connection kept for later is good still |
| `conn.into_duplex()` | the same connection as a `tls.Duplex`, a handle: one task reads it (`read`) while others write (`write_all`), and none waits for another; `socket()` is the TCP connection underneath, for its limits |
| `conn.alpn()` | the protocol agreed on, `""` for none |
| `conn.peer_certificates()` | the server's certificates, its own first; none on the server's side |
| `conn.server_name()` | the name connected to; in a server, the one the client asked for, `""` for none |
| `conn.resumed()` | whether the two knew each other by a [ticket](#std-tls.resumption) |
| `conn.close()` | says goodbye and closes |

## Which certificates are trusted {#std-tls.roots}

| `tls.Config` | |
|---|---|
| `roots: none` | the system's: what the browsers of this machine trust |
| `roots: pool` | only these: a company's own authority |
| `alpn: ["h2"]` | protocols to offer |
| `tickets: tls.Tickets.new()` | come back to a server [without the certificate's work](#std-tls.resumption) |
| `insecure_skip_verify: true` | any certificate at all: anyone on the way can read and change everything. For a test on your own machine, never in a program that ships |

The system's are, in this order: the files `SSL_CERT_FILE` and
`SSL_CERT_DIR` name; on macOS its own roots, with what you or an
administrator trust or distrust for SSL in Keychain Access; elsewhere the
bundle the system keeps in `/etc`, on Android the folder of its own. iOS
tells its roots to no program: there the system is asked about each server's
chain (`Pool.asks_system`).

`tls.x509` reads certificates and checks chains:
`tls.x509.system_roots()` is the system's pool,
`tls.x509.Pool` one of your own. A certificate that is itself in the pool
is trusted too, without an authority above it.

## A server {#std-tls.server also=tls.server,tls.Identity,tls.ServerConfig}

`tls.server(tcp, config)` does the handshake with a client that has
connected and gives the same `Conn` as `tls.connect`.

```mete
const std := @import("std")
const tls := std.tls

fn main() -> ! {
	let me := try tls.Identity.self_signed(["localhost"])
	let trusted := me.pool()
	let config := tls.ServerConfig{identities: tls.Identities.new([me.clone()]), alpn: ["echo"]}
	let l := try std.net.listen("127.0.0.1:0")
	let port := l.port()

	std.task.spawn(fn() {
		while true {
			let tcp := l.accept() else break
			let mine := config.clone()
			std.task.spawn(fn() {
				tcp.set_timeout(std.time.Duration.secs(10))
				let mut c := tls.server(tcp, mine) else return    // it has closed `tcp`
				let mut buf: [4096]u8
				let n := c.read(buf[..]) else 0
				c.write_all(buf[..n]) else {}
				c.close()
			})
		}
	})

	let mut c := try tls.connect("127.0.0.1:{port}", "localhost", tls.Config{roots: trusted, alpn: ["echo"]})
	try c.write_all("hello".bytes())
	let mut buf: [4096]u8
	let n := try c.read(buf[..])
	print(std.unicode.utf8.from_bytes_lossy(buf[..n]))    // hello
	print(c.alpn())    // echo
	c.close()
}
```

Call it in the connection's own task, with a time limit on `tcp`: it waits
for what the client says, and one that says nothing must not hold up
`accept`.

### Its certificate {#std-tls.identity also=tls.IdentityError}

| Call | Gives |
|---|---|
| `tls.Identity.load("fullchain.pem", "privkey.pem")` | from two PEM files: the certificate with those between it and the authority after it, and the private key |
| `tls.Identity.from_pem(certificates, key)` | the same from text |
| `tls.Identity.self_signed(names)` | a new certificate for host names and IP addresses, signed by its own key, for tests and a first try; good for 30 days, or `days:` |
| `me.pool()`, `me.certificate_pem()` | what a client needs to trust it: `Config.roots`, `curl --cacert` |

Everything is checked when it is loaded, so a mistake is seen at the start
and not by the first visitor:

| `tls.IdentityError` | |
|---|---|
| `NotRead(path, why)` | a file cannot be read |
| `Certificate(why)`, `Key(why)` | not a certificate for a server; not a key, or one that cannot sign |
| `WrongKey(subject)` | the key is not this certificate's |
| `Order(why)` | a certificate is not signed by the next one |
| `Expired(subject, on)`, `NotYetValid(subject, from)` | the time of one of them is over, or has not come |

The key may be on P-256, P-384, Ed25519 or RSA. P-256 is the one to take:
every client knows it, while browsers do not take Ed25519, and RSA costs the
server two to three times as much a connection. The key is in no error, and
a `print` of an `Identity` or a `ServerConfig` does not show it.

### Several names {#std-tls.names also=tls.Identities}

`tls.Identities.new([site, shop])` holds the certificates of a server. A
client is shown the one that has the name it asks for, `*.site.com` ones
included.

| The client asks for | It gets |
|---|---|
| a name of one certificate | that one |
| a name of two, say one on P-256 and one with RSA | the first whose signature it takes |
| a name of none | the alert `unrecognized_name`; `tls.server` gives `Protocol` with the name in it |
| no name: it came by IP address | the first |

This holds for one certificate too: a server with a certificate for
`site.com` refuses a client that asks for `www.site.com`.

### A new certificate {#std-tls.renew}

`Identities` is a handle: its copies, those in each `ServerConfig` too, are
the same. `replace` gives it other certificates while the server runs:

```mete
const tls := @import("std").tls

fn main() -> ! {
	let old := try tls.Identity.self_signed(["site.test"])
	let ids := tls.Identities.new([old])
	let config := tls.ServerConfig{identities: ids}
	print(config.identities)    // tls.Identities(site.test)

	// Later, when the new files are there: load, and only then replace.
	let new := try tls.Identity.self_signed(["site.test", "shop.test"])
	ids.replace([new])
	print(config.identities.choose("shop.test", [0x0403]) != none)    // true
}
```

The next handshake uses the new ones; open connections stay as they are. If
`Identity.load` fails, nothing has changed and the old certificate still
serves: log the error and try again. Nothing watches the files by itself; do
it in a task with a timer, or when a signal comes.

### Coming back {#std-tls.resumption also=tls.Tickets}

After a handshake the server gives the client tickets. A client that shows
one on its next connection is sent no certificate and checks none, which is
most of the work on both sides. The keys of the connection are new each
time.

A server does it by itself: the tickets' keys are in `Identities`, random,
another each day, and a ticket is good for a day. They are never written
down, so after a restart, and at another machine behind the same name, a
client simply does a full handshake, as it does with a ticket that is too
old or changed.

A client needs a place for its tickets:
`tls.Config{tickets: tls.Tickets.new()}`, one for all its connections. An
`http.Client` has one. `conn.peer_certificates()` are then those of the
connection the ticket is from.

- Make one `Identities` and copy it. One made for each connection has the
  key of no ticket.
- The tickets go out with the server's first data: a server that never
  sends any gives none.
- `replace` leaves the tickets good: a client that was here comes in for up
  to a day without seeing the new certificate. If the old key was stolen,
  restart the server, or make a new `Identities`.

### What is agreed on {#std-tls.server-choice}

| | The server takes |
|---|---|
| protocol | the first of `ServerConfig.alpn` that the client names. None in common: the client is refused. A client that names none, or an empty `alpn`: `conn.alpn()` is `""` |
| cipher | AES-GCM where the machine has instructions for it, ChaCha20-Poly1305 where it has not or the client puts it first |
| key exchange | X25519, P-256, P-384, in this order; one the client has sent a key for comes first |

A client that has nothing newer than TLS 1.2 is refused with
`protocol_version`, and `tls.server` gives `Version`.

## Errors {#std-tls.errors}

| `tls.TlsError` | When |
|---|---|
| `Certificate(why)` | (client) the certificate is for another name, has expired, or is signed by nobody trusted; `why` says which |
| `Version(why)` | the other side does not speak TLS 1.3 |
| `Alert(code, name)` | the other side refused, with its reason: to a server, `bad_certificate` or `unknown_ca` says that the client does not trust it |
| `Protocol(why, alert)` | what came is not TLS, or was changed on the way, or the two have nothing in common; `alert` is what the other side was told |
| `Io(why)` | the connection underneath failed, or nobody answered |
| `Closed` | the other side has ended the connection |

```mete
const tls := @import("std").tls

fn main() {
	match tls.connect("127.0.0.1:1", "localhost", tls.Config{}) {
		ok(_) => print("connected")
		Io(_) => print("nobody there")          // nobody there
		err(e) => print(e)
	}
}
```

A `Certificate` error is not one to try again: show it, do not turn the
check off.

## Not here {#std-tls.not}

| Looked for | Is |
|---|---|
| `https://` | `std.http`: `http.get("https://…")` |
| `https://` in a server | `http.ServerOptions{tls: …}` ([HTTPS](#std-http.https)) |
| 0-RTT (data before the handshake is done) | not in std: whoever records it can send it again |
| tickets that several machines know | not in std |
| TLS 1.2 and older | not spoken; who has nothing newer is `Version` |
| client certificates | not in std, on neither side |
| TLS inside QUIC | `tls.handshake.Client.over_quic`, `tls.server_handshake.Server.over_quic`: the handshake alone, its messages and secrets by level, for who builds a QUIC |
| hashes, signatures, keys | `std.crypto` |
