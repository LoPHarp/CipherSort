#!/usr/bin/env python3
# LoPHarp · CipherSort
"""Reads a .csort file using only docs/FORMAT.md and PyNaCl (pip install pynacl).

Usage: check_format.py FILE PASSWORD [KEYFILE]
"""
import base64
import hmac
import json
import struct
import sys
import unicodedata

from nacl import bindings as na
from nacl.hashlib import blake2b

MAGIC = b"\x89CSORT\x1a\n"


def subkey(master, number):
    # crypto_kdf_derive_from_key: BLAKE2b with the id as salt and the context as person
    return blake2b(b"", digest_size=32, key=master, salt=struct.pack("<Q", number) + bytes(8),
                   person=b"CSORTv3_" + bytes(8)).digest()


def read(data, password, key_file=None):
    assert data[:8] == MAGIC and data[8:11] == b"\x03\x01\x01"
    passes, memory = struct.unpack_from("<II", data, 12)
    assert 1 <= passes <= 16 and 8192 <= memory <= 2 * 1024 * 1024
    secret = unicodedata.normalize("NFC", password).encode()
    if data[11] & 1:
        digest = blake2b(key_file, digest_size=32).digest()
        secret = blake2b(secret, digest_size=32, key=digest).digest()
    master = na.crypto_pwhash_alg(32, secret, data[20:36], passes, memory * 1024, na.crypto_pwhash_ALG_ARGON2ID13)
    check = blake2b(data[:64], digest_size=16, key=subkey(master, 2)).digest()
    assert hmac.compare_digest(check, data[64:80]), "wrong password or damaged header"

    state = na.crypto_secretstream_xchacha20poly1305_state()
    na.crypto_secretstream_xchacha20poly1305_init_pull(state, data[36:60], subkey(master, 1))
    at = 80 + struct.unpack_from("<I", data, 60)[0] + 17
    meta, tag = na.crypto_secretstream_xchacha20poly1305_pull(state, data[80:at], data[:80])
    assert tag == na.crypto_secretstream_xchacha20poly1305_TAG_PUSH
    plain = b""
    while True:
        block = data[at:at + 65536 + 17]
        assert block, "the file was cut"
        at += len(block)
        part, tag = na.crypto_secretstream_xchacha20poly1305_pull(state, block)
        plain += part
        if tag == na.crypto_secretstream_xchacha20poly1305_TAG_FINAL:
            assert at == len(data), "extra bytes after the end"
            return json.loads(meta), plain


if __name__ == "__main__":
    raw = open(sys.argv[1], "rb").read()
    if raw.startswith(b"-----BEGIN"):
        raw = base64.b64decode(b"".join(raw.split(b"-----")[2].split()))
    info, text = read(raw, sys.argv[2], open(sys.argv[3], "rb").read() if len(sys.argv) > 3 else None)
    print(json.dumps(info, ensure_ascii=False), file=sys.stderr)
    sys.stdout.buffer.write(text)
