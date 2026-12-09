"""Audit the exact military receipt prefix exported by the full-engine runner."""
import argparse
import json
import logging
import re
from pathlib import Path

from audit_personality_prefix import meta
from observatory_evidence import rows, uint
from observatory_segment_prefix import committed_prefix, verify_selected_files

LOG = logging.getLogger(__name__)
KINDS = ("production", "proposal", "peace", "deployment", "member", "effect", "row")
INITIAL = 14695981039346656037
U64 = (1 << 64) - 1


def extend(digest, payload):
    for byte in len(payload).to_bytes(8, "little") + payload:
        digest = ((digest ^ byte) * 1099511628211) & U64
    return digest


def segment(path, start, end, prior):
    result = dict(prior)
    started, closed = set(), set()
    for row in rows(path, ("tick", "kind", "event", "index", "hash", "payload")):
        kind = row["kind"]
        if kind not in result or kind in closed:
            raise ValueError("Invalid military history series")
        tick = uint(row["tick"], "tick", U64)
        index = uint(row["index"], "index", U64)
        digest = uint(row["hash"], "hash", U64)
        n, previous = result[kind]
        if kind not in started:
            if (row["event"] != "boundary" or tick != start or row["payload"]
                    or (index, digest) != (n, previous)):
                raise ValueError("Military history segment prefix mismatch")
            started.add(kind)
        elif row["event"] == "record":
            if (tick != end or index != n + 1 or not re.fullmatch(
                    r"(?:[0-9a-f]{2}){1,512}", row["payload"])):
                raise ValueError("Invalid military receipt framing")
            if extend(previous, bytes.fromhex(row["payload"])) != digest:
                raise ValueError("Military receipt hash mismatch")
            result[kind] = index, digest
        elif (row["event"] == "boundary" and tick == end and not row["payload"]
              and (index, digest) == result[kind]):
            closed.add(kind)
        else:
            raise ValueError("Invalid military history boundary")
    if started != set(KINDS) or closed != started:
        raise ValueError("Missing military history boundary")
    if result["deployment"][0] != result["effect"][0] or result["member"][0] != result["row"][0]:
        raise ValueError("Unresolved military transactions in committed history")
    return result


def audit(root, through):
    info = meta(root / "run.meta")
    if info.get("military_history_version") != "1":
        raise ValueError("Unsupported military history export")
    name = f"seed-{info['requested_seed']}.military-history.csv"
    result = dict.fromkeys(KINDS, (0, INITIAL))
    for start, end, folder in committed_prefix(root, through):
        verify_selected_files(folder, meta(folder / "segment.meta"), {name}, {name})
        result = segment(folder / name, start, end, result)
    return {"through_tick": through, "series": {
        key: {"count": count, "hash": digest} for key, (count, digest) in result.items()}}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", type=int, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(audit(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Military history prefix audit failed")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
