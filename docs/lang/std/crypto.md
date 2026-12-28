# std.crypto {#std-crypto}

`std.crypto` is hashes, passwords, encryption, signatures and random
bytes, all written in Mete. `mete doc std.crypto` lists every item.

```mete
const std := @import("std")
const crypto := std.crypto
const hex := std.encoding.hex

fn main() -> ! {
	print(hex.encode(crypto.sha256.sum("abc".bytes())))     // ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad

	let stored := try crypto.password.hash("sir".bytes())
	print(crypto.password.verify("sir".bytes(), stored))    // true
	print(crypto.password.verify("boshqa".bytes(), stored)) // false
}
```

Everything works on bytes: `"text".bytes()` in, `[..]u8` out, and
`std.encoding.hex` or `base64` to write them down.

## Which one {#std-crypto.which}

| You want | Take |
|---|---|
| to store a user's password | `crypto.password.hash`, `verify` |
| a session id, a key, a token in a link | `crypto.random.token(32)`, `crypto.random.bytes(32)` |
| to know whether a file changed | `crypto.sha256.sum(data)`; `crypto.blake3.blake3(data)` is faster |
| to know that a message is from someone with the key | `crypto.hmac(crypto.Algorithm.Sha256, key, data)`, `hmac_verify` |
| to hide data | `crypto.XChaCha20Poly1305` |
| others to check that you wrote it | `crypto.ed25519` |
| a common key with someone over an open line | `crypto.x25519`, then `crypto.hkdf` |
| a key from a password | `crypto.argon2id` |
| a fast hash for a table, a checksum | [std.hash](#std-hash): not for security |

`md5`, `sha1`, AES-CBC and AES-CTR are for formats that ask for them.

## Hashes {#std-crypto.hash}

`sha256.sum(data)`, `sha512.sum`, `sha3.sum256`, `blake2.blake2b`,
`blake3.blake3`. For data that comes in pieces make the hasher:

```mete
const std := @import("std")
const crypto := std.crypto

fn main() {
	let mut h := crypto.sha256.Sha256.new()
	h.write("ab".bytes())
	h.write("c".bytes())
	print(h.sum() == crypto.sha256.sum("abc".bytes()))      // true
	let tag := crypto.hmac(crypto.Algorithm.Sha256, "key".bytes(), "msg".bytes())
	print(crypto.hmac_verify(crypto.Algorithm.Sha256, "key".bytes(), "msg".bytes(), tag))   // true
}
```

Compare a secret with `hmac_verify` or `crypto.constant_time_eq`: `==`
stops at the first difference, and the time it takes tells where.

## Encryption {#std-crypto.seal}

`seal` hides the data and marks it, `open` gives it back only when nobody
changed it. A key is 32 random bytes, and a nonce is new for each
message; it is no secret and goes with the message.

```mete
const std := @import("std")
const crypto := std.crypto

fn main() -> ! {
	let key := crypto.random.bytes(32)
	let box := try crypto.XChaCha20Poly1305.new(key)
	let nonce := crypto.random.bytes(box.nonce_size())
	let mut sealed := try box.seal(nonce, "maxfiy".bytes(), [])
	print(try std.unicode.utf8.from_bytes(try box.open(nonce, sealed, [])))      // maxfiy

	sealed[0] = 255 - sealed[0]
	print(box.open(nonce, sealed, []))          // CipherError.Authentication
}
```

The last argument is data that is not hidden but must not change either:
a user's number, a version. `AesGcm` and `ChaCha20Poly1305` have the same
calls with a nonce of 12 bytes, too short to take at random for very many
messages under one key.

## Signatures and shared keys {#std-crypto.sign}

```mete
const std := @import("std")
const crypto := std.crypto

fn main() -> ! {
	let mine := crypto.ed25519.PrivateKey.generate()
	let signature := mine.sign("shartnoma".bytes())
	print(crypto.ed25519.verify(mine.public(), "shartnoma".bytes(), signature))     // true
	print(crypto.ed25519.verify(mine.public(), "Shartnoma".bytes(), signature))     // false

	let a := crypto.x25519.PrivateKey.generate()
	let b := crypto.x25519.PrivateKey.generate()
	let secret := try a.shared(b.public())
	print(secret == try b.shared(a.public()))   // true
	print(len(try crypto.hkdf(crypto.Algorithm.Sha256, secret, [], "chat v1".bytes(), 32)))     // 32
}
```

`crypto.rsa` and `crypto.weierstrass` (P-256, P-384) are for keys others
have made; `crypto.keys` reads and writes them as PEM and DER.

## Errors {#std-crypto.errors}

| Error | When |
|---|---|
| `CipherError.Authentication` | the key is another, or the data was changed: use none of it |
| `CipherError.InvalidKeyLength(len)`, `InvalidNonceLength(len)` | the wrong number of bytes |
| `KdfError` | numbers a key derivation cannot work with |
| `keys.KeyError.Malformed(why)`, `Unsupported(what)` | a key file that is damaged; one of another curve, or with a password |

`password.verify` and `ed25519.verify` answer `false` to anything that is
not right, damaged text included.

## Edge cases {#std-crypto.edges}

| Case | What happens |
|---|---|
| the same password hashed twice | two different texts: each has its own salt; compare with `verify` |
| `password.hash` | takes some tens of milliseconds and 64 MiB on purpose |
| a nonce used twice with one key | nothing stops it, and the secret is lost: take a new one each time |
| `crypto.random` | the system's source; it does not fail and cannot be seeded, `std.rand` can |
| the length of `sealed` | the text's and 16 bytes |

## Not here {#std-crypto.not}

| Looked for | Is |
|---|---|
| `bcrypt` | `crypto.password` (Argon2id); `crypto.scrypt` for old data |
| `hashlib.sha256(x).hexdigest()` | `hex.encode(crypto.sha256.sum(x))` |
| `secrets.token_urlsafe` | `crypto.random.token(n)` |
| TLS, certificates | [std.tls](#std-tls) |
| JWT | not in std: `http.signed`, or `hmac` over Base64 |
| UUID | [std.uuid](#std-uuid) |
