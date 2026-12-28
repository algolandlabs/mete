# Serve HTTP {#howto-http-server}

A small JSON service with a list all requests share, and its test:

```mete
const std := @import("std")
const http := std.http
const json := std.encoding.json
const task := std.task

struct Note {
	id: i64
	text: str
}

// What a client sends: no id yet.
struct NewNote {
	text: str
}

struct State {
	next_id: i64 = 1
	notes: map[i64]Note = {}
}

fn id_of(req: http.Request) -> i64 {
	(req.param("id") else "").parse_int() else 0
}

fn build() -> http.App {
	// A handle: each closure has its own copy of it, all to one lock.
	let state := task.Mutex[State].new(State{})
	let mut app := http.App.new()
	app.get("/notes", fn(_req: http.Request) -> http.Response {
		let s := state.lock()               // to the end of the block
		let mut all: [..]Note = []
		for _, note in s.notes {
			all.append(note.clone())
		}
		http.Response.json_text(json.stringify(all))
	})
	app.post("/notes", fn(req: http.Request) -> http.Response {
		let sent := json.decode[NewNote](req.text() else "") else |e| {
			return http.Response.problem(400, "bad note", "{e}")
		}
		let mut s := state.lock()
		let note := Note{id: s.next_id, text: sent.text}
		s.next_id += 1
		s.notes[note.id] = note.clone()
		http.Response.json_text(json.stringify(note)).status(http.status.CREATED)
	})
	app.get("/notes/:id", fn(req: http.Request) -> http.Response {
		let s := state.lock()
		let note := s.notes.get(id_of(req)) else {
			return http.Response.problem(404, "no such note", "")
		}
		http.Response.json_text(json.stringify(note))
	})
	app.delete("/notes/:id", fn(req: http.Request) -> http.Response {
		let id := id_of(req)
		let mut s := state.lock()
		if not id in s.notes {
			return http.Response.problem(404, "no such note", "")
		}
		s.notes.remove(id)
		http.Response.new(http.status.NO_CONTENT)
	})
	app
}

fn main() {
	// To serve: `try http.serve("127.0.0.1:8080", build())`.
	let mut c := http.testing.Client.new(build())
	print(c.post("/notes", "\{\"text\": \"non\"\}", "application/json").code)     // 201
	print(http.testing.text(c.get("/notes")))   // [{"id":1,"text":"non"}]
	print(c.post("/notes", "?", "application/json").code)    // 400
	print(http.testing.text(c.get("/notes/1")))             // {"id":1,"text":"non"}
	print(c.delete("/notes/1").code)        // 204
	print(c.get("/notes/1").code)           // 404
}
```

To end on Ctrl+C after the open requests: [running a server](#std-http.run).

For the world outside serve HTTPS: with the two files a certificate
authority gives, `main` is

```mete {.skip}
fn main() -> ! {
	let me := try std.tls.Identity.load("site.crt", "site.key")
	let config := std.tls.ServerConfig{identities: std.tls.Identities.new([me])}
	try http.serve_with("0.0.0.0:443", build(), http.ServerOptions{tls: config})
}
```

A second server on port 80 that sends browsers there, and new certificates
without a restart: [HTTPS](#std-http.https). More:
[std.http](#std-http), [shared state](#concurrency.shared).
