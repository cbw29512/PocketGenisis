"""Actual local paid teaching, bounded fractional cadence and labor replay."""
from collections import Counter
from observatory_evidence import rows, uint

FIELDS = ("tick", "pixel_id", "teacher_id", "community_id", "event_kind",
          "work", "drawn", "admitted", "teacher_level", "teaching_credit_before",
          "teaching_credit_after", "teaching_interval")


def receipts(folder, prefix):
    for r in rows(folder / f"{prefix}.research-rolls.csv", FIELDS):
        level, before, after, interval = (uint(r[k], k, 10000) for k in FIELDS[-4:])
        if not level:
            if before or after or interval:
                raise ValueError("Unpaid lesson invented teacher benefit")
            continue
        tick, learner, teacher, community = (uint(r[k], k, (1 << 64)-1) for k in FIELDS[:4])
        if (not tick or min(learner, teacher) < 3 or learner == teacher or not community or
                r["event_kind"] != "5" or r["work"] != "0" or r["drawn"] != "0" or
                r["admitted"] != "0" or not 1 <= level <= 5 or before >= 10000 or after >= 10000):
            raise ValueError("Invalid actual paid teaching receipt")
        saved, remainder = divmod(before+6000*level, 10000)
        if after != remainder or interval != 60-saved:
            raise ValueError("Teaching fractional cadence mismatch")
        yield tick, teacher, learner, level, before, after, interval


def paid_rows(folder, prefix):
    for tick, teacher, *_ in receipts(folder, prefix):
        yield tick, teacher, 13


def audit(segments, info):
    if info.get("teaching_work_version") != "1":
        raise ValueError("Unsupported paid teaching policy")
    prefix = f"seed-{info['requested_seed']}"
    credit, next_at, paid, saved_ticks = 0, 0, 0, 0
    levels = Counter()
    for start, end, folder in segments:
        for tick, _, _, level, before, after, interval in receipts(folder, prefix):
            if not start < tick <= end or tick < next_at or before != credit:
                raise ValueError("Discontinuous paid teaching cadence or carry")
            credit, next_at = after, tick+interval
            paid += 1
            saved_ticks += 60-interval
            levels[str(level)] += 1
    return {"paid_lessons": paid, "levels": dict(levels), "saved_interval_ticks": saved_ticks,
            "fractional_credit": credit}
