"""Stream the committed unified host death archive through the checkpoint guard."""
import os
import stat
import struct
import zlib

HEADER = struct.Struct("<I4H3QH")
TAIL = struct.Struct("<QBQB")
U32 = struct.Struct("<I")
U64 = struct.Struct("<Q")
MAGIC = 0x484C4750
# storage/lab_full_history_segment.hpp and storage/lab_citizen_fields.hpp.
VERSION = (3, 30, 5202)
RECORD_SIZE = 509
# Unified ordinary modifier v2 widened pending treatment by one byte.
FORMATS = {VERSION: RECORD_SIZE, (4, 31, 5202): 510, (5, 32, 5202): 518, (6, 33, 5202): 526, (7, 34, 5202): 534, (8, 35, 5202): 542, (9, 36, 5202): 550, (10, 37, 5202): 568, (11, 38, 5202): 576, (12, 39, 5202): 584, (13, 40, 5202): 592, (14, 41, 5202): 600}
CAPACITY = 64
EVENTS = {0: None, 1: "hazard", 2: "asteroid",
          3: "nuclear_warfare", 4: "strategic_warfare"}


def retired_records(root, checkpoint, *, archive_directory=None):
    """Yield the exact published prefix. Exhaust the iterator to verify totals."""
    from observatory_live_checkpoint import fnv1a

    archive_directory = root / "checkpoint" if archive_directory is None else archive_directory
    count = int(checkpoint["external_deaths"])
    if not count:
        return
    expected = (int(checkpoint["profile_identity"]), int(checkpoint["accepted_seed"]))
    done, digest = 0, fnv1a(b"")
    previous = (0, 0)
    causes = [0]*len(checkpoint["external_death_causes"])
    max_size = HEADER.size + CAPACITY * max(FORMATS.values()) + U32.size
    selected_format = None
    while done < count:
        path = archive_directory / f"lab-history-{done}.pglh"
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
        with os.fdopen(fd, "rb") as stream:
            if not stat.S_ISREG(os.fstat(stream.fileno()).st_mode):
                raise ValueError("Retired history is not a regular file")
            data = stream.read(max_size + 1)
        if not HEADER.size + min(FORMATS.values()) + U32.size <= len(data) <= max_size:
            raise ValueError("Retired history segment length mismatch")
        magic, version, bio, rules, capacity, profile, seed, first, rows = HEADER.unpack_from(data)
        wire = (version, bio, rules)
        record_size = FORMATS.get(wire)
        if (magic != MAGIC or record_size is None or (selected_format is not None and wire != selected_format) or capacity != CAPACITY
                or (profile, seed) != expected or first != done
                or not 1 <= rows <= min(CAPACITY, count - done)
                or len(data) != HEADER.size + rows * record_size + U32.size):
            raise ValueError("Retired history segment identity or bounds mismatch")
        selected_format = wire
        if zlib.crc32(data[:-4]) != U32.unpack_from(data, len(data)-4)[0]:
            raise ValueError("Retired history segment CRC mismatch")
        for offset in range(HEADER.size, len(data)-4, record_size):
            ident = U64.unpack_from(data, offset)[0]
            tick, cause, event, kind = TAIL.unpack_from(data, offset + record_size - TAIL.size)
            if (not 3 <= ident < int(checkpoint["next_pixel_id"])
                    or (tick, ident) <= previous or tick > checkpoint["tick"]
                    or not 1 <= cause <= len(causes) or kind not in EVENTS
                    or bool(event) != bool(kind)):
                raise ValueError("Invalid retired history record")
            previous = (tick, ident)
            causes[cause-1] += 1
            yield ident, tick, cause, str(event) if event else None, EVENTS[kind]
        digest = fnv1a(data[HEADER.size:-4], digest)
        done += rows
    if (str(digest) != checkpoint["external_history_fingerprint"]
            or [str(c) for c in causes] != checkpoint["external_death_causes"]):
        raise ValueError("Retired history does not match checkpoint prefix")


def verify_retired_history(root, checkpoint, result, *, archive_directory=None):
    target = int(result["identity"]["pixel_id"])
    matched = None
    for ident, *death in retired_records(root, checkpoint, archive_directory=archive_directory):
        if ident == target:
            if matched is not None:
                raise ValueError("Duplicate retired Pixel")
            matched = tuple(death)
    if matched and matched[0] <= result["checkpoint_tick"]:
        fields = ("death_tick", "death_cause_code", "death_event_id", "death_event_kind")
        if matched != tuple(result[key] for key in fields):
            raise ValueError("Timeline death does not match retired history")
        result["retired_death_verified"] = True
