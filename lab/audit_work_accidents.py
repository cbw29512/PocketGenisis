"""Reconcile actual paid work with accident exposure, dice and death archive."""
from itertools import zip_longest
from collections import Counter

from audit_career_time import paid_work_rows, tracked_roles
from audit_predator_prefix import next_word, MASK
from observatory_evidence import rows, uint

DOMAIN = 0x574F524B41434331
FIELDS = ("tick", "actor_id", "role_id", "x", "y", "event_id",
          "winning_faces", "total_faces", "roll", "damage_roll",
          "health_before", "health_after", "damage")


def replay(seed, row, policy="3"):
    _, a = next_word(seed ^ DOMAIN)
    _, b = next_word(a ^ row["actor_id"])
    state = b ^ row["tick"]

    def die(faces=1000):
        nonlocal state
        state, value = next_word(state)
        while value < (1 << 64) % faces:
            state, value = next_word(state)
        return value % faces

    roll = die()
    if policy == "4":
        # Independently reconstruct both conditional dice. Failed gates
        # must not draw either die, and use zero only as an absent marker.
        severity, detail = (die(10)+1, die(100)+1) if roll == 0 else (0, 0)
        damage_roll = (severity-1)*100+detail-1 if severity else 1000
        if (row["severity_roll"], row["detail_roll"]) != (severity, detail):
            raise ValueError("Work accident conditional magnitude mismatch")
    else:
        damage_roll = die() if roll == 0 else 1000
    health = row["health_before"]
    damage = min(health, 1 + damage_roll//10) if roll == 0 else 0
    if (not 1 <= health <= 100 or
            (row["winning_faces"], row["total_faces"], row["roll"],
             row["damage_roll"], row["damage"], row["health_after"]) !=
            (1, 1000, roll, damage_roll, damage, health-damage)):
        raise ValueError("Work accident dice or damage mismatch")
    if "injury_severity" in row and row["injury_severity"] != (1 + damage_roll//100 if damage else 0):
        raise ValueError("Work accident injury severity mismatch")


def earlier_death(cause, impact_version):
    return 1 <= cause <= 7 or (cause == 11 and impact_version in ("4", "5", "6", "7", "8"))


def audit(info, segments, prefix, people):
    policy = info.get("work_accident_version")
    if policy not in ("1", "2", "3", "4"):
        raise ValueError("Missing work accident policy")
    seed = uint(info["accepted_seed"], "seed", MASK)
    cap, width, height = (uint(info[k], k) for k in
                          ("active_capacity", "map_width", "map_height"))
    if not cap or not width or not height:
        raise ValueError("Invalid work accident profile")
    namespace = 1 << 63 if info.get("combined_hazard_version") == "1" else 0
    fatalities = {(p["id"], p["last"]) for p in people
                  if p["dead"] and p["cause"] == 8}
    identities = {p["id"]: p for p in people}
    if policy in ("2", "3", "4") and len(identities) != len(people):
        raise ValueError("Duplicate occupational identity")
    seen = set()
    totals = Counter()
    roles = Counter()
    version = info.get("injury_severity_evidence_version")
    if version not in (None, "1"):
        raise ValueError("Unsupported injury severity evidence")
    fields = FIELDS + (("injury_severity",) if version == "1" else ())
    if policy in ("2", "3", "4"):
        if version != "1":
            raise ValueError("Missing severity policy for occupational disposition")
        fields += ("canceled_cause",)
    if policy == "4":
        fields += ("severity_roll", "detail_roll")
    allowed_roles = tracked_roles(info)
    canceled_roles = Counter()
    severities = Counter()
    for start, end, folder in segments:
        work = paid_work_rows(info, folder, prefix)
        receipts = rows(folder/f"{prefix}.work-accidents.csv", fields)
        previous = start
        previous_actor = 0
        ordinal = 0
        for task, raw in zip_longest(work, receipts):
            if task is None or raw is None:
                raise ValueError("Missing or extra work accident exposure")
            r = {k:uint(raw[k], k, MASK) for k in fields}
            tick, actor, role = task
            if policy in ("3", "4"):
                valid_order = start < tick <= end and (tick > previous or
                    (tick == previous and actor > previous_actor))
                ordinal = ordinal+1 if tick == previous else 1
            else:
                valid_order = previous < tick <= end
                ordinal = 1
            if ((r["tick"],r["actor_id"],r["role_id"]) != task or
                    not valid_order or ordinal > cap or role not in allowed_roles or
                    r["event_id"] != (namespace | (tick*cap+ordinal)) or r["x"] >= width or r["y"] >= height):
                raise ValueError("Work accident exposure identity mismatch")
            previous, previous_actor = tick, actor
            roles[str(role)] += 1
            if policy in ("2", "3", "4"):
                person = identities.get(actor)
                if person is None or not person["birth"] <= tick <= person["last"]:
                    raise ValueError("Occupational actor outside lifetime")
                cause = r["canceled_cause"]
                earlier = person["dead"] and person["last"] == tick and earlier_death(person["cause"], info.get("spectrum_impact_version"))
                if cause:
                    if (not earlier or cause != person["cause"] or
                            (r["winning_faces"], r["total_faces"], r["roll"], r["damage_roll"],
                             r["health_before"], r["health_after"], r["damage"], r["injury_severity"]) !=
                            (0, 1000, 1000, 1000, 0, 0, 0, 0) or
                            (policy == "4" and (r["severity_roll"] or r["detail_roll"]))):
                        raise ValueError("Invalid occupational cancellation")
                    canceled_roles[str(role)] += 1
                    totals["canceled"] += 1
                    continue
                if earlier:
                    raise ValueError("Accident assessed after earlier death")
            replay(seed, r, policy)
            if r.get("injury_severity"):
                severities[str(r["injury_severity"])] += 1
            totals["opportunities"] += 1
            totals["accidents"] += int(r["roll"] == 0)
            totals["injuries"] += int(r["damage"] > 0 and r["health_after"] > 0)
            totals["fatalities"] += int(r["health_after"] == 0)
            totals["damage"] += r["damage"]
            if r["health_after"] == 0:
                seen.add((actor,tick))
    if seen != fatalities:
        raise ValueError("Work accident receipts disagree with death archive")
    return dict(**{k:totals[k] for k in ("opportunities","accidents","injuries","fatalities","damage")},
                expected_accidents=totals["opportunities"]/1000,
                role_opportunities={role: count-canceled_roles[role] for role, count in roles.items()},
                **({"completed_paid_tasks": sum(roles.values()), "canceled_before_assessment": totals["canceled"],
                    "role_cancellations": dict(canceled_roles)} if policy in ("2", "3", "4") else {}),
                scope="actual_completed_paid_task_exposure",
                **({"injury_severity_counts": {str(i): severities[str(i)] for i in range(1,11)}} if version == "1" else {}))
