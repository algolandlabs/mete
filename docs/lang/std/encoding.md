# std.encoding {#std-encoding}

`std.encoding` is the formats data takes as text and as bytes. The larger
ones have a page each; this page has the small ones.

| Module | Is | Page |
|---|---|---|
| `encoding.json` | JSON | [std.encoding.json](#std-json) |
| `encoding.toml` | TOML, settings files | [std.encoding.toml](#std-toml) |
| `encoding.csv` | rows of fields | [std.encoding.csv](#std-csv) |
| `encoding.xml` | XML | [std.encoding.xml](#std-xml) |
| `encoding.base64`, `base32`, `hex` | bytes as text | [below](#std-encoding.base64) |
| `encoding.pem` | bytes between `-----BEGIN` lines | [below](#std-encoding.pem) |
| `encoding.binary` | numbers as bytes | [below](#std-encoding.binary) |

A module is taken by its name:

```mete
const std := @import("std")
const base64 := std.encoding.base64
const hex := std.encoding.hex

fn main() -> ! {
	let text := base64.encode("hello".bytes())
	print(text)                                 // aGVsbG8=
	let bytes := try base64.decode(text)
	print(str.from_utf8(bytes))                 // hello
	print(hex.encode(bytes[..]))                // 68656c6c6f
}
```

These modules work on bytes: `s.bytes()` gives a string's, and
`str.from_utf8(bytes)` makes a string of bytes that are UTF-8 (an optional:
`none` when they are not).

## base64 {#std-encoding.base64}

Three bytes as four characters. Four encodings:

| Encoding | Alphabet's last two | Padding `=` | For |
|---|---|---|---|
| `base64.standard` | `+` `/` | yes | mail, PEM; `base64.encode` and `base64.decode` are this one |
| `base64.standard_raw` | `+` `/` | no | |
| `base64.url` | `-` `_` | yes | |
| `base64.url_raw` | `-` `_` | no | URLs, file names, JWT |

```mete
const base64 := @import("std").encoding.base64

fn main() -> ! {
	let bytes: [..]u8 = [251, 255, 254]
	print(base64.encode(bytes[..]))             // +//+
	print(base64.url_raw.encode(bytes[..]))     // -__-
	print(base64.standard_raw.encode("hi".bytes()))    // aGk
	print(try base64.url_raw.decode("-__-"))    // [251, 255, 254]
	print(base64.encode("".bytes()) == "")      // true
}
```

Reading is strict, so that one piece of data has one text:

| The text | Is |
|---|---|
| has a character outside the alphabet, a space or a line break too | `Error.InvalidByte(pos, byte)` |
| lacks its padding, or has padding the encoding has none of | `Error.InvalidPadding(pos)` |
| has a length no encoder writes (one character) | `Error.InvalidLength(len)` |
| ends in a character with bits left over (`aGl=`) | `Error.NonCanonical(pos)` |
| is in the other alphabet (`-_` given to `standard`) | `Error.InvalidByte` |

```mete
const base64 := @import("std").encoding.base64

fn main() {
	print(base64.decode("aGVsbG8"))             // Error.InvalidPadding(pos: 7)
	print(base64.decode("aGVs bG8="))           // Error.InvalidByte(pos: 4, byte: 32)
	print(base64.decode("-__-"))                // Error.InvalidByte(pos: 0, byte: 45)
}
```

A text with line breaks in it (a mail's, a key file's body) is joined
first: `text.replace("\n", "")`; a text whose padding was cut off is read
by the `_raw` encoding.

## hex {#std-encoding.hex}

A byte as two digits.

```mete
const hex := @import("std").encoding.hex

fn main() -> ! {
	let bytes: [..]u8 = [171, 1]
	print(hex.encode(bytes[..]))                // ab01
	print(hex.encode_upper(bytes[..]))          // AB01
	print(try hex.decode("AB01"))               // [171, 1]
	print(hex.decode("ab0"))                    // Error.OddLength(len: 3)
	print(hex.decode("ab 01"))                  // Error.InvalidByte(pos: 2, byte: 32)
}
```

`decode` reads both cases and nothing else: no `0x` in front, no spaces,
no colons between the bytes. `hex.describe(e)` is an error as a sentence.
One number in hex is not this module's: `"{n:x}"` writes it
([str](#str.format)).

## base32 {#std-encoding.base32}

Five bytes as eight characters, capital letters and the digits 2 to 7: for
keys a person types (the secret of a one-time password). `base32.standard`
(what `base32.encode` and `base32.decode` are), `standard_raw` without
padding, and `base32.hex`, `hex_raw` with the alphabet `0-9 A-V`, whose
texts sort as their bytes do.

```mete
const base32 := @import("std").encoding.base32

fn main() -> ! {
	print(base32.encode("hello".bytes()))       // NBSWY3DP
	print(base32.encode("hi".bytes()))          // NBUQ====
	print(base32.standard_raw.encode("hi".bytes()))    // NBUQ
	print(try base32.decode("nbswy3dp"))        // [104, 101, 108, 108, 111]
}
```

Small letters are read as capitals. The errors are base64's four.

## pem {#std-encoding.pem}

Bytes as base64 between a `-----BEGIN LABEL-----` and an
`-----END LABEL-----` line: how keys and certificates are kept in files.

```mete
const pem := @import("std").encoding.pem

fn main() -> ! {
	let bytes: [..]u8 = [1, 2, 3]
	let text := pem.encode("PUBLIC KEY", bytes[..])
	print(text == "-----BEGIN PUBLIC KEY-----\nAQID\n-----END PUBLIC KEY-----\n")    // true

	let blocks := try pem.decode("a note before\n{text}")
	print(len(blocks))                          // 1
	print(blocks[0].label)                      // PUBLIC KEY
	print(blocks[0].bytes)                      // [1, 2, 3]
	print(pem.find(blocks[..], "CERTIFICATE") == none)    // true
}
```

`decode` gives every block of a text in order, and passes over what is
before, between and after them; `find` takes the first block of a label.
The base64 lines are 64 characters when written, any length when read.

| Error | The text |
|---|---|
| `PemError.NoBlock` | has no `-----BEGIN` line |
| `PemError.Unterminated(label)` | has a block without its `-----END` line, or with another label on it |
| `PemError.BadBase64(label)` | has a block whose base64 does not read |

## binary {#std-encoding.binary}

Numbers as bytes of a fixed width, for file formats and what goes over a
network. The order of the bytes is said at each call:
`binary.ByteOrder.Big` (the highest byte first: the order of networks and
of most file formats) or `binary.ByteOrder.Little` (what the machine
itself does).

```mete
const binary := @import("std").encoding.binary

fn main() -> ! {
	let mut out: [..]u8
	binary.append_u16(out, 513, binary.ByteOrder.Little)
	binary.append_u32(out, 1, binary.ByteOrder.Big)
	print(out)                                  // [1, 2, 0, 0, 0, 1]

	print(try binary.read_u16(out[..], binary.ByteOrder.Little))    // 513
	print(try binary.read_u16(out[..], binary.ByteOrder.Big))       // 258
	print(try binary.read_u32(out[2..], binary.ByteOrder.Big))      // 1
	print(binary.read_u64(out[..2], binary.ByteOrder.Big))          // Error.Short(needed: 8, have: 2)
}
```

| Calls | Do |
|---|---|
| `read_u8` … `read_u64`, `read_i8` … `read_i64`, `read_f32`, `read_f64` | read a number from the start of a view; to read further on, slice the view: `bytes[4..]` |
| `append_u8` … `append_f64` | add a number's bytes to a dynamic array |
| `put_u16` … `put_f64` | write a number into a view that has the room; `Error.Short` when it has not |
| `append_uvarint`, `append_varint`, `uvarint`, `varint`, `uvarint_len` | numbers of a varying width, 7 bits a byte (Protocol Buffers' varints); the readers give the number and how many bytes it took |
| `pack(value, order)`, `pack_into(out, value, order)` | every field of a struct of numbers, one after another, with no padding between |
| `binary.Reader.new(r, order)`, `binary.Writer.new(w, order)` | the same over an `io.Reader` and an `io.Writer`: `r.u16()`, `w.f32(x)`, `r.bytes(n)` |

```mete
const std := @import("std")
const binary := std.encoding.binary
const io := std.io

struct Header {
	magic: u16
	size: u32
	flag: u8
}

fn main() -> ! {
	let packed := binary.pack(Header{magic: 0xCAFE, size: 12, flag: 7}, binary.ByteOrder.Big)
	print(packed)                               // [202, 254, 0, 0, 0, 12, 7]

	let mut r := binary.Reader.new(io.Buffer.from_bytes(packed), binary.ByteOrder.Big)
	print(try r.u16())                          // 51966
	print(try r.u32())                          // 12
	print(try r.u8())                           // 7
	print(r.u8())                               // IoError.UnexpectedEof

	let mut varints: [..]u8
	binary.append_uvarint(varints, 300)
	print(varints)                              // [172, 2]
	print(try binary.uvarint(varints[..]))      // (300, 2)
}
```

A read that has too few bytes says so (`Error.Short(needed, have)`, or
`IoError.UnexpectedEof` from a `Reader`); none reads past the end. There
is no `unpack`: a struct is read back a field at a time, in the order
`pack` wrote them.

## Edge cases {#std-encoding.edges}

| Case | What happens |
|---|---|
| no bytes | every `encode` gives `""`, every `decode("")` gives `[]` |
| a text with a line break at its end, read by `base64.decode` or `hex.decode` | `Error.InvalidByte`: trim it first (`text.trim()`) |
| `base64.decode` of a text made by `url` | `Error.InvalidByte` at the first `-` or `_`: the encodings do not read each other's |
| `hex.decode("0xab")` | `Error.InvalidByte` at the `x` |
| `binary.read_u16` of one byte | `Error.Short(needed: 2, have: 1)` |
| `binary.pack` of a struct with a string or an array that grows | a compile error: only fields of a fixed size |

## Not here {#std-encoding.not}

| Looked for | Is |
|---|---|
| `btoa`, `atob`, `b64encode` | `base64.encode(s.bytes())`, `base64.decode(text)` |
| `bytes.hex()`, `binascii.hexlify`, `hex::encode` | `hex.encode(bytes)` |
| a number as hex (`ff`, `0xff`) | `"{n:x}"`, `"0x{n:x}"` |
| a text in hex read as a number | `hex.decode("000000ff")` for the bytes, then `binary.read_u32(bytes[..], binary.ByteOrder.Big)` |
| `struct.pack("<HI", a, b)` | `binary.append_u16(out, a, binary.ByteOrder.Little)`, then the next; or `binary.pack` of a struct |
| `to_be_bytes`, `from_le_bytes` | `binary.append_u32`, `binary.read_u32` with the order |
| URL encoding (`%20`) | `std.http.url.encode_component(text)` |
| a hash (SHA-256), a checksum | `std.hash`, `std.crypto` |
| compression (gzip) | `std.compress` |
| YAML, MessagePack, Protocol Buffers | not in std; varints for the last are in `binary` |
