"""Summarize recorded disease opportunities, not inferred infections."""
from collections import Counter, defaultdict

from observatory_evidence import rows, uint

KINDS = ("introduction_gate", "introduction_exposure", "contact_exposure", "recovery_immunity")
EVENTS = ("introduction", "transmission", "recovery", "fatal", "immunity_expired")


def summarize(segments, prefix, disease_deaths):
    counts = Counter()
    draws = defaultdict(lambda: dict(attempts=0, successes=0, expected_successes=0.0, skipped=0))
    expected_faces = Counter()
    # Match each observed case/recovery to its actual draw receipt, keyed
    # by tick, strain and identity, rather than just comparing totals.
    for start, end, folder in segments:
        events = folder / f"{prefix}.disease.csv"
        rolls = folder / f"{prefix}.disease-rolls.csv"
        events_due = Counter()
        rolls_due = Counter()
        gates = Counter()
        selections = Counter()
        # Missing files are not zero disease. This profile requires both ledgers.
        for row in rows(events, ("tick", "event", "strain", "pixel_id")):
            tick = uint(row["tick"], "tick")
            if not start < tick <= end or row["event"] not in EVENTS:
                raise ValueError("Invalid disease event")
            counts[row["event"]] += 1
            kind = row["event"]
            if kind in ("introduction", "transmission", "recovery"):
                events_due[(tick, row["strain"], row["pixel_id"], kind)] += 1
        for row in rows(rolls, ("tick", "roll_kind", "drawn", "success", "winning_faces",
                                "total_faces", "skip_reason", "strain", "pixel_id")):
            tick, kind = uint(row["tick"], "tick"), row["roll_kind"]
            if not start < tick <= end or kind not in KINDS:
                raise ValueError("Invalid disease roll")
            record = draws[kind]
            group = (tick, row["strain"])
            if kind == "introduction_exposure":
                selections[group] += 1
            if row["drawn"] == "0":
                if (kind != "introduction_exposure" or row["skip_reason"] not in
                        ("protected_citizen", "dead", "immune", "already_ill") or
                        any(row[k] for k in ("success", "winning_faces", "total_faces"))):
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
            if kind == "introduction_gate" and row["success"] == "1":
                gates[group] += 1
            outcome = {"introduction_exposure": "introduction",
                       "contact_exposure": "transmission",
                       "recovery_immunity": "recovery"}.get(kind)
            if outcome and (kind == "recovery_immunity" or row["success"] == "1"):
                rolls_due[(tick, row["strain"], row["pixel_id"], outcome)] += 1
        if gates != selections or events_due != rolls_due:
            raise ValueError("Disease opportunity and event receipts do not reconcile")
    if counts["fatal"] != disease_deaths:
        raise ValueError("Disease fatality ledger mismatch")
    for kind in KINDS:
        draws[kind]["expected_successes"] = expected_faces[kind] / 10000
    return dict(events={kind: counts[kind] for kind in EVENTS},
                opportunities=dict(draws), raw_dice_faces_recorded=False)
