"""Summarize recorded disease opportunities, not inferred infections."""
from collections import Counter, defaultdict

from observatory_evidence import rows, uint

KINDS = ("introduction_gate", "introduction_exposure", "contact_exposure", "recovery_immunity")
EVENTS = ("introduction", "transmission", "recovery", "fatal", "immunity_expired")


def summarize(segments, prefix, disease_deaths):
    counts = Counter()
    draws = defaultdict(lambda: dict(attempts=0, successes=0, expected_successes=0.0, skipped=0))
    expected_faces = Counter()
    for start, end, folder in segments:
        events = folder / f"{prefix}.disease.csv"
        rolls = folder / f"{prefix}.disease-rolls.csv"
        # Missing files are not zero disease. This profile requires both ledgers.
        for row in rows(events, ("tick", "event", "strain")):
            tick = uint(row["tick"], "tick")
            if not start < tick <= end or row["event"] not in EVENTS:
                raise ValueError("Invalid disease event")
            counts[row["event"]] += 1
        for row in rows(rolls, ("tick", "roll_kind", "drawn", "success", "winning_faces",
                                "total_faces", "skip_reason")):
            tick, kind = uint(row["tick"], "tick"), row["roll_kind"]
            if not start < tick <= end or kind not in KINDS:
                raise ValueError("Invalid disease roll")
            record = draws[kind]
            if row["drawn"] == "0":
                if not row["skip_reason"] or any(row[k] for k in ("success", "winning_faces", "total_faces")):
                    raise ValueError("Invalid skipped disease opportunity")
                record["skipped"] += 1
                continue
            faces = uint(row["winning_faces"], "winning faces", 10000)
            if (row["drawn"] != "1" or row["total_faces"] != "10000"
                    or row["success"] not in ("0", "1") or row["skip_reason"]):
                raise ValueError("Invalid actual disease draw")
            if (faces == 0 and row["success"] == "1") or (faces == 10000 and row["success"] == "0"):
                raise ValueError("Impossible disease outcome")
            record["attempts"] += 1
            record["successes"] += int(row["success"])
            expected_faces[kind] += faces
    if counts["fatal"] != disease_deaths:
        raise ValueError("Disease fatality ledger mismatch")
    for kind in KINDS:
        draws[kind]["expected_successes"] = expected_faces[kind] / 10000
    return dict(events={kind: counts[kind] for kind in EVENTS},
                opportunities=dict(draws), raw_dice_faces_recorded=False)
