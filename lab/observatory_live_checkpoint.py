"""Pin the published host archive envelope, without locking its writer.

The C++ runner owns semantic admission. This checks the envelope CRC,
lengths and run identity, not authenticity or external genealogy.
"""
import os
import stat
import struct
import zlib

from audit_personality_prefix import meta
from observatory_evidence import uint

# storage/lab_full_archive_checkpoint_header.hpp; explicit little-endian.
BASE = struct.Struct("<I6HB4Q")
HISTORY = struct.Struct("<4Q2I")
CAUSE_COUNTS = {3: 6, 4: 7, 5: 11}
MAGIC = 0x464C4750
MAX_U64 = (1 << 64) - 1
BLOCK = 65536


def exact(stream, count):
    data = stream.read(count)
    if len(data) != count:
        raise ValueError("Truncated checkpoint envelope")
    return data


def committed_checkpoint(root):
    info = meta(root / "run.meta")
    if info["schema"] != "1":
        raise ValueError("Unsupported run metadata schema")
    # Atomic rename pins the opened inode; do not follow symlinks or FIFOs.
    path = root / "checkpoint" / "full-world.pglf"
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as stream:
        before = os.fstat(stream.fileno())
        if not stat.S_ISREG(before.st_mode):
            raise ValueError("Checkpoint is not a regular file")
        base = exact(stream, BASE.size)
        magic, version, law, width, height, active, resident, count, seed, tick, cadence, profile = BASE.unpack(base)
        causes = CAUSE_COUNTS.get(version)
        if magic != MAGIC or causes is None or law not in (1, 2) or count not in (7, 8):
            raise ValueError("Unsupported archive checkpoint envelope")
        expected = (width, height, active, resident, seed, cadence, profile)
        fields = ("map_width", "map_height", "active_capacity", "history_capacity",
                  "accepted_seed", "cadence", "profile_identity")
        if not cadence or expected != tuple(uint(info[k], k, MAX_U64) for k in fields):
            raise ValueError("Checkpoint run identity mismatch")
        history = exact(stream, HISTORY.size)
        requested, retired, fingerprint, next_id, living, archived = HISTORY.unpack(history)
        if (requested != uint(info["requested_seed"], "requested seed", MAX_U64)
                or next_id < 3 or retired > next_id - 3
                or next_id - 3 - retired != living + archived
                or living > active or living + archived > resident):
            raise ValueError("Checkpoint history identity mismatch")
        cause_bytes = exact(stream, causes * 8)
        if sum(struct.unpack("<" + "Q" * causes, cause_bytes)) != retired:
            raise ValueError("Checkpoint external death counts disagree")
        lengths = exact(stream, count * 4)
        parts = struct.unpack("<" + "I" * count, lengths)
        if not all(parts) or stream.tell() + sum(parts) + 4 != before.st_size:
            raise ValueError("Checkpoint component lengths disagree")
        crc = zlib.crc32(base + history + cause_bytes + lengths)
        remaining = sum(parts)
        while remaining:
            block = exact(stream, min(BLOCK, remaining))
            crc = zlib.crc32(block, crc)
            remaining -= len(block)
        if struct.unpack("<I", exact(stream, 4))[0] != crc or stream.read(1):
            raise ValueError("Checkpoint CRC mismatch")
        after = os.fstat(stream.fileno())
        if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
            raise ValueError("Checkpoint changed during read")
    return {"tick": tick, "accepted_seed": str(seed), "requested_seed": str(requested),
            "profile_identity": str(profile), "source_revision": info["source_revision"],
            "external_deaths": str(retired), "external_history_fingerprint": str(fingerprint),
            "scope": "published_archive_envelope_crc_not_semantic_restore"}


def live_pixel(root, ident, table="pixels", start_tick=0, end_tick=None,
               offset=0, limit=1000):
    from observatory_pixel_segments import query
    checkpoint = committed_checkpoint(root)
    if not checkpoint["tick"]:
        raise ValueError("No committed positive-tick history yet")
    result = query(root, checkpoint["tick"], ident, table, start_tick, end_tick, offset, limit)
    for key in ("accepted_seed", "profile_identity", "source_revision"):
        if result[key] != checkpoint[key]:
            raise ValueError("Run identity changed during observation")
    result["checkpoint_envelope"] = checkpoint
    return result
