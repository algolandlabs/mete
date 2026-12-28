# Ask a server over HTTP {#howto-http-client}

```mete {.skip}
const std := @import("std")
const http := std.http
const json := std.encoding.json

struct Repo {
	full_name: str
	stargazers_count: i64
}

fn main() -> ! {
	let client := http.Client.new().with_header("User-Agent", "salom")
	let reply := try client.get("https://api.github.com/repos/rust-lang/rust")
	if not reply.ok() {
		print("the server says {reply.code}")
		return
	}
	let repo := try json.decode[Repo](try reply.text())
	print("{repo.full_name}: {repo.stargazers_count}")
}
```

| You want | Do |
|---|---|
| to send JSON | `client.post_json(url, value)` |
| to log in | `Client.new().with_bearer(token)` |
| to wait less | `client.timeout = time.Duration.secs(5)` |
| to ask one server many times | one `Client.new()` for all: it keeps the connection; `http.get` opens one each time |
| several at once | a `task.spawn` for each with a copy of the client, then `join`: over HTTP/2 they share one connection |
| to say what went wrong | `http.client.describe(e)` |

A 404 is an answer, not an error. More: [std.http](#std-http).
