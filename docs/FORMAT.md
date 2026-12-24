# CipherSort file format, version 3

Extension `.csort`. All numbers are little-endian. Everything is built from libsodium primitives.

## Container

| Offset | Size | Field | Value |
|---:|---:|---|---|
| 0 | 8 | magic | `89 43 53 4F 52 54 1A 0A` (`\x89CSORT\x1A\n`) |
| 8 | 1 | version | `3` |
| 9 | 1 | key derivation | `1` = Argon2id 1.3 |
| 10 | 1 | cipher | `1` = XChaCha20-Poly1305 secretstream |
| 11 | 1 | flags | bit 0: a key file is required; other bits must be 0 |
| 12 | 4 | passes | Argon2id `opslimit` |
| 16 | 4 | memory, KiB | Argon2id `memlimit` / 1024 |
| 20 | 16 | salt | random |
| 36 | 24 | stream header | from `crypto_secretstream_xchacha20poly1305_init_push` |
| 60 | 4 | metadata size | plain size of the metadata block, at most 65536 |
| 64 | 16 | header check | keyed BLAKE2b-128 of bytes 0..63 |
| 80 | metadata size + 17 | metadata block | encrypted |
| … | up to 65536 + 17 each | data blocks | encrypted |

The metadata block and the data blocks are messages of one secretstream, in order:

1. Metadata: tag `PUSH`, additional data = the whole 80-byte header. The plain text is a JSON object padded with spaces to a multiple of 256 bytes: `name`, `size`, `modified` (milliseconds since 1970), and for text files `text: true`, `encoding`, `eol` (`LF`, `CRLF` or `CR`).
2. Data: every block holds 65536 bytes except the last one. All but the last carry tag `MESSAGE`, the last carries `FINAL`. An empty file has one empty `FINAL` block. Nothing may follow the `FINAL` block.

## Keys

```
secret = UTF-8 bytes of the password in Unicode NFC
if a key file is used:
    digest = BLAKE2b-256(contents of the key file)
    secret = BLAKE2b-256(key = digest, message = secret)

master     = Argon2id(secret, salt, passes, memory), 32 bytes
stream key = crypto_kdf_derive_from_key(id = 1, context = "CSORTv3_", master), 32 bytes
header key = crypto_kdf_derive_from_key(id = 2, context = "CSORTv3_", master), 32 bytes
line key   = crypto_kdf_derive_from_key(id = 3, context = "CSORTv3_", master), 32 bytes
```

Levels offered by the app:

| Level | Passes | Memory |
|---|---:|---:|
| Fast | 3 | 64 MiB |
| Strong (default) | 3 | 256 MiB |
| Maximum | 4 | 1 GiB |

A reader must check the numbers before using them: passes 1..16, memory 8 MiB..2 GiB. Anything else is refused, so a hostile file cannot eat all memory.

## Reading

1. Check the magic, the version and the limits.
2. Derive the keys and compare the header check in constant time. A mismatch means a wrong password, a wrong key file or a damaged header.
3. Decrypt the metadata, then the blocks. A block that fails means a damaged file. An end without `FINAL` means the file was cut.
4. Use the output only after `FINAL` was seen.

## Text form

The same container in base64, 64 characters per line, between

```
-----BEGIN CIPHERSORT-----
-----END CIPHERSORT-----
```

Text around it and any spaces or line breaks inside are ignored.

## Hidden lines

One line of a list, encrypted in place:

```
csort1$<passes>$<memory KiB>$<salt>$<nonce + box>
```

`salt` (16 bytes) and `nonce + box` (24 bytes, then the ciphertext with its 16-byte tag) are base64url without padding. The box is XChaCha20-Poly1305-IETF under the line key, the additional data is everything before it, up to and including the last `$`. The password goes through the same steps as above, without a key file.

## Old formats (reading only)

| Version | Content |
|---|---|
| 1.0 | `("CHECK_PASS_OK" + text) XOR password`, the password repeats |
| 2.0 XOR | `("CPSORT" + "X") XOR password`, then `text XOR password` starting from the first password byte again |
| 2.0 RC4 | `("CPSORT" + "R") XOR password`, then `RC4(password, text)` |

Both are broken by design: the first bytes are known, so anyone can read the first 13 (1.0) or 7 (2.0) bytes of the password from the file. CipherSort 3 opens these files and always saves them in the new format.

## Test file

`tests/data/sample.csort`, password `demo-password`, no key file, passes 3, memory 64 MiB. It holds `tests/data/plain.txt`. `tests/check_format.py` reads it without any CipherSort code.
