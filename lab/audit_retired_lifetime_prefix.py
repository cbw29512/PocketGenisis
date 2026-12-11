"""Reconcile the committed retired death prefix with the Pixel event ledger."""
from observatory_evidence import rows, uint
from observatory_pixel_segments import fatal_event, profile_death_causes
from observatory_retired_history import retired_records


def reconcile_deaths(root, segments, info, checkpoint):
    """Compare complete prefixes in sequence with constant history memory."""
    fields = ("tick", "event", "pixel_id", "death_cause", "death_event_id", "death_event_kind")
    causes = profile_death_causes(info)
    records = retired_records(root, checkpoint)
    archived = next(records, None)
    matched, resident = 0, 0
    last = (0, 0)
    expected = int(checkpoint["external_deaths"])
    next_id = int(checkpoint["next_pixel_id"])
    for start, end, folder in segments:
        for row in rows(folder / f"seed-{info['requested_seed']}.pixels.csv", fields):
            if row["event"] != "death":
                continue
            tick = uint(row["tick"], "death tick")
            ident = uint(row["pixel_id"], "death Pixel ID", (1 << 64) - 1)
            cause = uint(row["death_cause"], "death cause")
            if (not start <= tick <= end or not 3 <= ident < next_id or cause not in causes
                    or (tick, ident) <= last):
                raise ValueError("Invalid death ledger chronology or identity")
            last = (tick, ident)
            event_id, event_kind = fatal_event(row, "death", cause)
            if archived is None:
                resident += 1
                continue
            if archived != (ident, tick, cause, event_id, event_kind):
                raise ValueError("Retired death prefix disagrees with Pixel event ledger")
            matched += 1
            # Exhausts the disk iterator and verifies checksum/fingerprint
            # even for the last record in the last committed archive file.
            archived = next(records, None)
    if archived is not None or matched != expected or resident != int(checkpoint["resident_deaths"]):
        raise ValueError("Incomplete death ledger for retired prefix or resident tail")
    return {"retired_deaths_matched": matched, "resident_deaths_counted": resident,
            "scope": "ordered_death_ledger_and_retired_disk_prefix"}
