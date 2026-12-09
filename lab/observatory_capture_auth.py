"""Authenticated operator-controlled capture bridge for existing device frames.

HMAC authenticates the trusted capture host, not the Elecrow firmware or
USB cable. The device protocol and RNG are unchanged. Provision the same
32-byte key privately on the sender and collector. No network or device
commands; use an operator-controlled read-only capture stream.
"""
import argparse
import hashlib
import hmac
import logging
import os
import stat
import sys
from pathlib import Path
from uuid import UUID

from observatory_device_relay import PREFIX, MAX_LINE, decode, ingest

LOG = logging.getLogger(__name__)
SIGNED = b"PG_CAPTURE_V1 "
DOMAIN = b"PocketGenesis capture v1\0"
SIGNED_MAX = len(SIGNED) + 64 + 1 + MAX_LINE


def key_from_file(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as stream:
        info = os.fstat(stream.fileno())
        if (not stat.S_ISREG(info.st_mode) or info.st_mode & 0o077
                or info.st_uid != os.geteuid() or info.st_size != 32):
            raise ValueError("Capture key must be a private 32-byte regular file")
        key = stream.read(33)
        if len(key) != 32:
            raise ValueError("Invalid capture key length")
        return key


def sign(frame, key, expected, official):
    decode(frame, expected, official)
    tag = hmac.new(key, DOMAIN + frame, hashlib.sha256).hexdigest().encode("ascii")
    return SIGNED + tag + b" " + frame


def verify(envelope, key, expected, official):
    if len(envelope) > SIGNED_MAX or not envelope.startswith(SIGNED):
        raise ValueError("Invalid authenticated capture envelope")
    tag, sep, frame = envelope[len(SIGNED):].partition(b" ")
    actual = hmac.new(key, DOMAIN + frame, hashlib.sha256).hexdigest().encode("ascii")
    if not sep or len(tag) != 64 or not hmac.compare_digest(tag, actual):
        raise ValueError("Capture authentication failed")
    return decode(frame, expected, official)


def accept(db, envelope, key, expected, official):
    obj = verify(envelope, key, expected, official)
    return ingest(db, obj, authenticated=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("sign", "receive"))
    parser.add_argument("--key-file", required=True, type=Path)
    parser.add_argument("--world-id", required=True, type=UUID)
    parser.add_argument("--official", action="store_true")
    parser.add_argument("--database", type=Path)
    args = parser.parse_args()
    try:
        if (args.mode == "receive") != (args.database is not None):
            raise ValueError("Database is required only in receive mode")
        key = key_from_file(args.key_file)
        maximum = MAX_LINE if args.mode == "sign" else SIGNED_MAX
        while (line := sys.stdin.buffer.readline(maximum + 1)):
            if len(line) > maximum:
                raise ValueError("Oversized capture line")
            if args.mode == "sign":
                if not line.startswith(PREFIX):
                    continue
                sys.stdout.buffer.write(sign(line, key, args.world_id, args.official))
                sys.stdout.buffer.flush()
            else:
                result = accept(args.database, line, key, args.world_id, args.official)
                LOG.info("Authenticated capture %s", result)
        return 0
    except (OSError, ValueError, TypeError):
        LOG.exception("Authenticated capture refused")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
