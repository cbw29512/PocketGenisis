"""Canonical shared teaching identity from the unified research writer."""
from itertools import zip_longest
from observatory_evidence import rows, uint

U64 = (1 << 64)-1
EVENT_FIELDS = ("tick", "pixel_id", "event_kind", "technology")
RECEIPT_FIELDS = EVENT_FIELDS + ("teacher_id", "community_id", "work", "drawn", "admitted")


def teaching_rows(path, fields):
    for ordinal, row in enumerate(rows(path, fields), 1):
        if uint(row["event_kind"], "research event kind", 7) == 5:
            yield ordinal, row


def identity(row):
    return (uint(row["tick"], "teaching tick"),
            uint(row["pixel_id"], "learner", U64),
            uint(row["technology"], "technology", 255))


def teaching_stream(folder, prefix, start, end, target, lower, upper):
    """Join each actual transfer to its single announcement in constant memory."""
    source = "research-rolls"
    receipts = teaching_rows(folder / f"{prefix}.{source}.csv", RECEIPT_FIELDS)
    announcements = teaching_rows(folder / f"{prefix}.events.csv", EVENT_FIELDS)
    last = start
    for receipt, announcement in zip_longest(receipts, announcements):
        if receipt is None or announcement is None:
            raise ValueError("Missing teaching receipt or announcement")
        ordinal, row = receipt
        event_ordinal, event = announcement
        tick, learner, technology = identity(row)
        teacher = uint(row["teacher_id"], "teacher", U64)
        community = uint(row["community_id"], "community", U64)
        # The actual teaching owner commits one successful transfer per tick.
        # No dice or paid research task is consumed for this teaching receipt.
        if (identity(event) != (tick, learner, technology) or not last < tick <= end
                or learner < 3 or not teacher or teacher == learner or not community
                or any(row[k] != "0" for k in ("work", "drawn", "admitted"))):
            raise ValueError("Invalid or replayed teaching receipt")
        last = tick
        roles = [key for key in ("pixel_id", "teacher_id") if row[key] == target]
        if roles and lower <= tick <= upper:
            ref = f"{source}:{start}:row:{ordinal}"
            yield tick, source, ordinal, {
                "source_table": source, "source_row": ordinal, "segment_start_tick": start,
                "matched_as": roles, "row": row, "receipt_ref": ref,
                "event_ref": f"teaching:{tick}:{learner}:{technology}",
                "evidence_refs": [ref, f"events:{start}:row:{event_ordinal}"],
            }
