"""Audit recorded conflict exposure; cannot prove unrecorded claim completeness."""
from collections import Counter
from contextlib import closing
from itertools import groupby
from conflict_replay import FIELDS, PEACE_FIELDS, MEAL_FIELDS, MAGNITUDE_FIELDS, replay, BLOCKED, FATAL, INJURED, MASK
from observatory_evidence import rows, uint
from audit_conflict_pulses import audit_pulse_stream


def audit(info, segments, prefix, people):
    version = info.get("conflict_runtime_version")
    if version not in ("1", "2", "3", "4"):
        raise ValueError("Missing conflict policy identity")
    fields = FIELDS + (PEACE_FIELDS if version in ("2", "3", "4") else ()) + (MEAL_FIELDS if version in ("3", "4") else ())
    if version == "4":
        fields += MAGNITUDE_FIELDS
    severities = Counter()
    seed = uint(info["accepted_seed"], "seed", MASK)
    year = uint(info["ticks_per_year"], "ticks per year")
    if year != 43200:
        raise ValueError("Invalid conflict runtime calendar")
    cap, width, height = (uint(info[k], k) for k in
                          ("active_capacity", "map_width", "map_height"))
    if not cap or not width or not height:
        raise ValueError("Invalid conflict profile")
    interval, gate, escalation, damage = (uint(info[k], k) for k in
        ("conflict_interval", "conflict_gate_faces", "conflict_escalation_faces", "conflict_max_damage"))
    if interval != 600 or not 1 <= gate < 1000 or not 1 <= escalation < 1000 or not 1 <= damage <= 100:
        raise ValueError("Invalid conflict runtime coefficients")
    identities = {p["id"]: p for p in people}
    if len(identities) != len(people):
        raise ValueError("Duplicate conflict identity record")
    fatalities = {(p["id"], p["last"]) for p in people if p["dead"] and p["cause"] == 9}
    combined = info.get("combined_conflict_version") == "1"
    if "combined_conflict_version" in info and not combined:
        raise ValueError("Unsupported combined conflict policy")
    namespace = 3 << 62 if combined else 0
    totals = Counter()

    def validated_records():
        previous_tick, previous_event, participants = 0, 0, set()
        for start, end, folder in segments:
            for raw in rows(folder/f"{prefix}.conflicts.csv", fields):
                r = {k: uint(raw[k], k, MASK) for k in fields}
                tick, event = r["tick"], r["event_id"]
                if tick != previous_tick:
                    participants.clear()
                if (not start < tick <= end or tick < previous_tick or event <= previous_event
                        or r["x"] >= width or r["y"] >= height or r["claimants"] > cap
                        or event != (namespace | (tick*2*width*height+2*(r["y"]*width+r["x"])+r["resource"]+1))):
                    raise ValueError("Invalid conflict exposure identity")
                if (tick % interval or r["resource"] not in ((0, 1) if version in ("3", "4") else (1,)) or
                        (r["gate_faces"], r["escalation_faces"], r["max_damage"]) != (gate, escalation, damage) or
                        any(r[f"base_{i}"] != 30 for i in range(3))):
                    raise ValueError("Conflict receipt differs from compiled runtime policy")
                for ident in (r["actor_id"], r["other_id"]):
                    person = identities.get(ident)
                    if (ident in participants or person is None
                            or not person["birth"] <= tick <= person["last"]):
                        raise ValueError("Duplicate or nonliving conflict participant")
                    if (person["initial"] not in (0, 18) or
                            (tick-person["birth"])//year + person["initial"] < 18):
                        raise ValueError("Underage or invalid conflict participant")
                    # The late phase follows ordinary mortality. Only its own fatal
                    # target can have a death record at the same tick.
                    if person["dead"] and person["last"] == tick and not (
                            ident == r["other_id"] and r["disposition"] == FATAL and person["cause"] == 9):
                        raise ValueError("Conflict participant died before late phase")
                    participants.add(ident)
                previous_tick, previous_event = tick, event
                replay(r, seed, version, width, height)
                if version == "4" and r["severity_roll"]:
                    severities[str(r["severity_roll"])] += 1
                if version in ("3", "4"):
                    totals["food_disputes"] += int(r["resource"] == 0)
                    totals["water_disputes"] += int(r["resource"] == 1)
                    totals["negotiated_meals"] += int(bool(r["peace_food_recipient"]))
                if version in ("2", "3", "4"):
                    totals["retreats"] += int(r["peace_kind"] == 1)
                    totals["negotiated_yields"] += int(r["peace_kind"] == 2)
                totals["opportunities"] += 1
                totals["blocked"] += int(r["disposition"] == BLOCKED)
                totals["drawn"] += int(r["gate_roll"] < 1000)
                totals["gate_winning_faces"] += r["gate_faces"] if r["gate_roll"] < 1000 else 0
                totals["gate_successes"] += int(r["gate_roll"] < r["gate_faces"])
                totals["injuries"] += int(r["disposition"] == INJURED)
                totals["fatalities"] += int(r["disposition"] == FATAL)
                totals["damage"] += r["damage"]
                if r["disposition"] == FATAL:
                    death = (r["other_id"], tick)
                    if death not in fatalities:
                        raise ValueError("Conflict receipts disagree with death archive")
                    fatalities.remove(death)
                yield tick, r["claimants"]

    def aggregate(records):
        # Each group is exhausted before requesting the next tick. No list
        # of per-pulse records or lifetime-sized pulse dictionary is built.
        for tick, group in groupby(records, key=lambda record: record[0]):
            count = claimants = 0
            for _, n in group:
                count += 1
                claimants += n
            yield tick, count, claimants

    with closing(validated_records()) as records:
        if "conflict_observation_version" in info:
            coverage = audit_pulse_stream(info, segments, prefix, aggregate(records))
        else:
            # Preserve the older isolated fixture path, including replay.
            for _ in records:
                pass
            coverage = None
    if fatalities:
        raise ValueError("Conflict receipts disagree with death archive")
    return dict(**({"injury_severity_counts": {str(i): severities[str(i)] for i in range(1,11)}} if version == "4" else {}),
                **({"pulse_coverage": coverage} if coverage is not None else {}),
                **({k: totals[k] for k in ("retreats", "negotiated_yields")} if version in ("2", "3", "4") else {}),
                **({k: totals[k] for k in ("food_disputes", "water_disputes", "negotiated_meals")} if version in ("3", "4") else {}), **{k: totals[k] for k in ("opportunities", "blocked", "drawn",
                 "gate_winning_faces", "gate_successes", "injuries", "fatalities", "damage")},
                expected_gate_successes=totals["gate_winning_faces"]/1000,
                scope="recorded_local_conflict_proposals_only")
