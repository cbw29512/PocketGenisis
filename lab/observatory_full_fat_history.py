"""Read one actual Pixel history page from an offline disposable PGFD v2 copy.

Use the trusted C++ verifier compiled with the exact writer profile and source
revision. No source writes, retirement, quarantine, official or active-card
access. The checkpoint fingerprint is an integrity guard, not attestation.
"""
import argparse
import json
import re
import subprocess
import tempfile
import sys
from pathlib import Path
from uuid import UUID

from observatory_device_relay import unique_object
from observatory_pixel_segments import MAX_PAGE, TABLES, query_verified
from observatory_retired_history import verify_retired_history
from observatory_segment_prefix import verify_segment_selection
from audit_personality_prefix import meta

U64 = (1 << 64) - 1
ATTEMPT = re.compile(r"segment-(0|[1-9][0-9]*)-(0|[1-9][0-9]*)-(0|[1-9][0-9]*)\.attempt")


def verified_prefix(root, verifier, world, seed, cadence, ident):
    if (world.version != 4 or not 0 <= seed <= U64 or not 1 <= cadence <= U64
            or not 1 <= ident <= U64):
        raise ValueError("Invalid disposable world identity")
    with tempfile.TemporaryDirectory(prefix="pg-fat-observer-") as scratch:
        try:
            output = subprocess.run(
                [str(verifier.resolve(strict=True)), str(root), world.hex,
                 str(seed), str(cadence), scratch, str(ident)], check=True, capture_output=True).stdout
        except subprocess.CalledProcessError as exc:
            raise ValueError("Native FAT checkpoint or journal rejected") from exc
    proof = json.loads(output, object_pairs_hook=unique_object)
    info, checkpoint = proof["info"], proof["checkpoint"]
    if (proof["world_id"] != world.hex or checkpoint["scope"] != "verified_disposable_pgfd_journal"
            or checkpoint["requested_seed"] != str(seed) or info["cadence"] != str(cadence)
            or not checkpoint["unified_history"] or not 1 <= checkpoint["tick"] <= U64
            or any(info[k] != checkpoint[k] for k in
                   ("requested_seed", "accepted_seed", "profile_identity", "source_revision"))):
        raise ValueError("Native observation identity mismatch")
    through, previous, segments = checkpoint["tick"], 0, []
    for start, end, name in proof["segments"]:
        match = ATTEMPT.fullmatch(name)
        if (not match or int(match[1]) != start or not start < end <= int(match[2])
                or start != previous or end > through):
            raise ValueError("Invalid native journal range")
        path = root / "segments" / name
        if path.is_symlink() or not path.is_dir():
            raise ValueError("Native journal source unavailable")
        verify_segment_selection(info, path, meta(path / "segment.meta"), verify_all=True)
        segments.append((start, end, path))
        previous = end
    if previous != through or str(len(segments)) != checkpoint["journal_count"]:
        raise ValueError("Native journal prefix incomplete")
    return proof, segments


def device_pixel(root, verifier, world, seed, cadence, ident, table="timeline",
                 start_tick=0, end_tick=None, offset=0, limit=MAX_PAGE):
    root, verifier = root.resolve(strict=True), verifier.resolve(strict=True)
    proof, segments = verified_prefix(root, verifier, world, seed, cadence, ident)
    checkpoint = proof["checkpoint"]
    if not 1 <= ident < int(checkpoint["next_pixel_id"]):
        raise ValueError("Pixel not in committed world")
    result = query_verified(proof["info"], segments, checkpoint["tick"], ident,
                            table, start_tick, end_tick, offset, limit)
    observed = proof["observed"]
    if (any(result["identity"][k] != observed[k] for k in
            ("pixel_id", "parent1", "parent2", "birth_tick"))
            or any(result[k] != observed[k] for k in
                   ("last_observed_tick", "death_tick", "death_cause_code",
                    "death_event_id", "death_event_kind"))):
        raise ValueError("Timeline does not match the admitted Pixel state")
    verify_retired_history(root, checkpoint, result, archive_directory=root)
    # The offline copy is required to be stable. Recheck the actual native
    # checkpoint and all source bytes before releasing a page to the viewer.
    after, _ = verified_prefix(root, verifier, world, seed, cadence, ident)
    if after != proof:
        raise ValueError("Native observation changed during query")
    result["checkpoint_envelope"] = checkpoint
    result["world_id"] = str(world)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("copy", type=Path)
    parser.add_argument("pixel_id", type=int)
    parser.add_argument("--verifier", type=Path, required=True)
    parser.add_argument("--world-id", type=UUID, required=True)
    parser.add_argument("--seed", type=int, required=True)
    parser.add_argument("--cadence", type=int, required=True)
    parser.add_argument("--table", choices=TABLES, default="timeline")
    parser.add_argument("--start-tick", type=int, default=0)
    parser.add_argument("--end-tick", type=int)
    parser.add_argument("--offset", type=int, default=0)
    parser.add_argument("--limit", type=int, default=MAX_PAGE)
    args = parser.parse_args()
    try:
        print(json.dumps(device_pixel(args.copy, args.verifier, args.world_id, args.seed,
                                     args.cadence, args.pixel_id, args.table, args.start_tick,
                                     args.end_tick, args.offset, args.limit),
                         ensure_ascii=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        print("Native Pixel history refused", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
