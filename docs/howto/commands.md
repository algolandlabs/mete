# Run another program {#howto-commands}

```mete
const os := @import("std").os

fn main() -> ! {
	let out := try os.Command.new("sort").with_args(["-r"]).stdin(os.Stdio.Null).output()
	print(out.status.success())                 // true

	let bad := try os.Command.new("ls").arg("/no/such/folder").output()
	if not bad.status.success() {
		print("ls failed with a message: {len(bad.stderr_text()) > 0}")      // ls failed with a message: true
	}
	print(os.which("no-such-program"))          // none
}
```

Arguments go as they are, with no shell between: no quoting is needed and
no `*` or `|` works. More: [running a program](#std-os.command),
[writing to it](#std-os.command.pipes).
