#!/usr/bin/env python3
"""Append a HypeAI SecureCore ECDSA-P256/SHA-256 trailer to kernel.bin.

The default key is the deterministic HypeAI *development* root: private scalar
1, whose public key is the P-256 base point. It is intentionally public and is
only a build-chain integrity/trust-plumbing key, not production key material.
Production images must use an offline private key and enroll/pin the matching
public key in SecureCore.
"""
import argparse
import hashlib
import hmac
import struct
from pathlib import Path

P = 0xFFFFFFFF00000001000000000000000000000000FFFFFFFFFFFFFFFFFFFFFFFF
A = P - 3
B = 0x5AC635D8AA3A93E7B3EBBD55769886BC651D06B0CC53B0F63BCE3C3E27D2604B
GX = 0x6B17D1F2E12C4247F8BCE6E563A440F277037D812DEB33A0F4A13945D898C296
GY = 0x4FE342E2FE1A7F9B8EE7EB4A7C0F9E162BCE33576B315ECECBB6406837BF51F5
N = 0xFFFFFFFF00000000FFFFFFFFFFFFFFFFBCE6FAADA7179E84F3B9CAC2FC632551
TRAILER_SIZE = 208
MAGIC = 0x3147495345595048  # b"HYPESIG1" little endian
VERSION = 1
ALG_ECDSA_P256_SHA256 = 1
DEV_PRIVATE_KEY = 1


def inv(value: int, modulo: int) -> int:
    return pow(value, modulo - 2, modulo)


def point_add(p1, p2):
    if p1 is None:
        return p2
    if p2 is None:
        return p1
    x1, y1 = p1
    x2, y2 = p2
    if x1 == x2 and (y1 + y2) % P == 0:
        return None
    if p1 == p2:
        slope = (3 * x1 * x1 + A) * inv(2 * y1, P) % P
    else:
        slope = (y2 - y1) * inv(x2 - x1, P) % P
    x3 = (slope * slope - x1 - x2) % P
    y3 = (slope * (x1 - x3) - y1) % P
    return x3, y3


def point_mul(scalar: int, point):
    result = None
    addend = point
    while scalar:
        if scalar & 1:
            result = point_add(result, addend)
        addend = point_add(addend, addend)
        scalar >>= 1
    return result


def bits2int(data: bytes) -> int:
    return int.from_bytes(data, "big")


def rfc6979_nonce(private_key: int, digest: bytes) -> int:
    x = private_key.to_bytes(32, "big")
    h1 = digest
    v = b"\x01" * 32
    k = b"\x00" * 32
    k = hmac.new(k, v + b"\x00" + x + h1, hashlib.sha256).digest()
    v = hmac.new(k, v, hashlib.sha256).digest()
    k = hmac.new(k, v + b"\x01" + x + h1, hashlib.sha256).digest()
    v = hmac.new(k, v, hashlib.sha256).digest()
    while True:
        v = hmac.new(k, v, hashlib.sha256).digest()
        candidate = bits2int(v)
        if 1 <= candidate < N:
            return candidate
        k = hmac.new(k, v + b"\x00", hashlib.sha256).digest()
        v = hmac.new(k, v, hashlib.sha256).digest()


def ecdsa_sign(private_key: int, digest: bytes):
    z = bits2int(digest)
    while True:
        nonce = rfc6979_nonce(private_key, digest)
        rx, _ = point_mul(nonce, (GX, GY))
        r = rx % N
        if r == 0:
            continue
        s = inv(nonce, N) * (z + r * private_key) % N
        if s != 0:
            return r, s


def verify(public_point, digest: bytes, r: int, s: int) -> bool:
    if not (1 <= r < N and 1 <= s < N):
        return False
    z = bits2int(digest)
    w = inv(s, N)
    u1 = z * w % N
    u2 = r * w % N
    point = point_add(point_mul(u1, (GX, GY)), point_mul(u2, public_point))
    return point is not None and point[0] % N == r


def strip_existing(data: bytes) -> bytes:
    if len(data) >= TRAILER_SIZE:
        magic = struct.unpack_from("<Q", data, len(data) - TRAILER_SIZE)[0]
        if magic == MAGIC:
            return data[:-TRAILER_SIZE]
    return data


def sign(payload: bytes) -> bytes:
    digest = hashlib.sha256(payload).digest()
    public_key = GX.to_bytes(32, "big") + GY.to_bytes(32, "big")
    r, s = ecdsa_sign(DEV_PRIVATE_KEY, digest)
    if not verify((GX, GY), digest, r, s):
        raise RuntimeError("generated ECDSA signature did not verify")
    key_id = hashlib.sha256(public_key).digest()[:16]
    trailer = struct.pack(
        "<QIIQ", MAGIC, VERSION, ALG_ECDSA_P256_SHA256, len(payload)
    )
    trailer += digest
    trailer += public_key
    trailer += r.to_bytes(32, "big")
    trailer += s.to_bytes(32, "big")
    trailer += key_id
    trailer += struct.pack("<II", 1, 0)  # flags: development key
    if len(trailer) != TRAILER_SIZE:
        raise AssertionError(len(trailer))
    return payload + trailer


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("kernel", type=Path)
    parser.add_argument("--in-place", action="store_true")
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    data = strip_existing(args.kernel.read_bytes())
    signed = sign(data)
    output = args.kernel if args.in_place else args.output
    if output is None:
        raise SystemExit("use --in-place or --output")
    output.write_bytes(signed)
    print(f"signed {args.kernel}: payload={len(data)} total={len(signed)}")


if __name__ == "__main__":
    main()
