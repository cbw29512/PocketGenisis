"""Send one checkpoint-verified experimental Pixel history page to a trusted viewer.

Operator-controlled stdin/stdout only. Authentication is for the capture host
and page bytes; this is not device attestation, encryption or public hosting.
"""
import argparse
import hashlib
import hmac
import json
import sys
from pathlib import Path
from uuid import UUID

from observatory_capture_auth import key_from_file
from observatory_device_relay import unique_object
from observatory_live_checkpoint import live_pixel
from observatory_live_history_html import render_history

DOMAIN = b"PocketGenesis experimental Pixel history v1\0"
PREFIX = b"PG_PIXEL_HISTORY_V1 "
MAX_ENVELOPE = 512 * 1024
MAX_ROWS = 100
U64 = (1 << 64) - 1
PAGE_FIELDS = (
    "identity", "origin_event", "death_tick", "death_cause", "death_event_id",
    "death_event_kind", "last_observed_tick", "coverage", "matched_rows",
    "checkpoint_tick", "table", "records", "next_offset", "source_coverage",
    "retired_death_verified",
)


def authentication(key, body):
    if len(key) != 32:
        raise ValueError("History key must be 32 bytes")
    return hmac.new(key, DOMAIN + body, hashlib.sha256).hexdigest().encode("ascii")


HOST_SCOPE = "experimental_committed_timeline"
NATIVE_SCOPE = "experimental_native_committed_timeline"


def validate_bounds(ident, offset, limit):
    if not 1 <= ident <= U64 or not 0 <= offset <= U64 or not 1 <= limit <= MAX_ROWS:
        raise ValueError("Invalid Pixel history page bounds")


def capture(root, world, ident, offset, limit, key):
    validate_bounds(ident, offset, limit)
    result = live_pixel(root, ident, "timeline", offset=offset, limit=limit, final_digest=True)
    if not result["checkpoint_envelope"]["unified_history"]:
        raise ValueError("Authenticated history requires the unified experimental host run")
    return _envelope_for(result, world, offset, limit, key, HOST_SCOPE)


def capture_native(root, verifier, world, seed, cadence, ident, offset, limit, key):
    """Only the verified offline native reader may supply this scope."""
    from observatory_full_fat_history import device_pixel

    validate_bounds(ident, offset, limit)
    result = device_pixel(root, verifier, world, seed, cadence, ident,
                          "timeline", offset=offset, limit=limit)
    checkpoint = result["checkpoint_envelope"]
    if (result["world_id"] != str(world)
            or checkpoint["scope"] != "verified_disposable_pgfd_journal"
            or not checkpoint["unified_history"]):
        raise ValueError("Authenticated native history requires admitted disposable journal")
    return _envelope_for(result, world, offset, limit, key, NATIVE_SCOPE)


def _envelope_for(result, world, offset, limit, key, scope):
    checkpoint = result["checkpoint_envelope"]
    obj = {
        "world_id": str(world), "scope": scope,
        "checkpoint_digest": checkpoint["digest"], "offset": offset, "limit": limit,
        "page": {k: result[k] for k in PAGE_FIELDS if k in result},
    }
    body = json.dumps(obj, ensure_ascii=True, allow_nan=False, separators=(",", ":")).encode("ascii")
    envelope = PREFIX + authentication(key, body) + b" " + body + b"\n"
    if len(envelope) > MAX_ENVELOPE:
        raise ValueError("Pixel history page is too large; use a smaller limit")
    return envelope


def verify_page(envelope, key, world, ident, through, digest, offset, limit, *, native=False):
    """Authenticate bytes before parsing; pin the exact request, with no stale fallback."""
    if (len(envelope) > MAX_ENVELOPE or not envelope.startswith(PREFIX)
            or not envelope.endswith(b"\n")):
        raise ValueError("Invalid Pixel history envelope")
    tag, sep, body = envelope[len(PREFIX):-1].partition(b" ")
    if not sep or len(tag) != 64 or not hmac.compare_digest(tag, authentication(key, body)):
        raise ValueError("Pixel history authentication failed")
    obj = json.loads(body, object_pairs_hook=unique_object)
    page = obj["page"]
    if (obj["world_id"] != str(world) or obj["scope"] != (NATIVE_SCOPE if native else HOST_SCOPE)
            or page["identity"]["pixel_id"] != str(ident) or page["checkpoint_tick"] != through
            or obj["checkpoint_digest"] != str(digest)
            or obj["offset"] != offset or obj["limit"] != limit or not 1 <= limit <= MAX_ROWS
            or not 0 <= offset <= U64 or not 1 <= ident <= U64 or not 1 <= through <= U64
            or not 0 <= digest <= U64
            or page["table"] != "timeline" or len(page["records"]) > limit):
        raise ValueError("Pixel history does not match the requested world, checkpoint or page")
    return page


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="mode", required=True)
    sender = sub.add_parser("capture")
    sender.add_argument("root", type=Path)
    native_sender = sub.add_parser("capture-native")
    native_sender.add_argument("root", type=Path)
    native_sender.add_argument("--verifier", required=True, type=Path)
    native_sender.add_argument("--seed", required=True, type=int)
    native_sender.add_argument("--cadence", required=True, type=int)
    viewer = sub.add_parser("view")
    viewer.add_argument("--native", action="store_true",
                        help="require the native disposable journal scope")
    viewer.add_argument("--through", required=True, type=int)
    viewer.add_argument("--checkpoint-digest", required=True, type=int)
    for command in (sender, native_sender, viewer):
        command.add_argument("--world-id", required=True, type=UUID)
        command.add_argument("--pixel-id", required=True, type=int)
        command.add_argument("--key-file", required=True, type=Path)
        command.add_argument("--offset", type=int, default=0)
        command.add_argument("--limit", type=int, default=MAX_ROWS)
    args = parser.parse_args()
    try:
        key = key_from_file(args.key_file)
        if args.mode == "capture":
            sys.stdout.buffer.write(capture(args.root, args.world_id, args.pixel_id,
                                            args.offset, args.limit, key))
        elif args.mode == "capture-native":
            sys.stdout.buffer.write(capture_native(args.root, args.verifier, args.world_id,
                args.seed, args.cadence, args.pixel_id, args.offset, args.limit, key))
        else:
            envelope = sys.stdin.buffer.read(MAX_ENVELOPE + 1)
            page = verify_page(envelope, key, args.world_id, args.pixel_id, args.through,
                               args.checkpoint_digest, args.offset, args.limit, native=args.native)
            sys.stdout.write(render_history(page))
        return 0
    except (OSError, ValueError, TypeError, KeyError, LookupError):
        print("Authenticated Pixel history refused", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
