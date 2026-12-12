"""Replay actual wound episode transitions and the existing D1000 assessment.

This is bounded active-episode accounting, not a reconstruction of unlogged
injury exposures or proof that every worker had a specific historical skill.
"""
from collections import Counter
from audit_predator_prefix import next_word, MASK
from observatory_evidence import rows, uint

DOMAIN = 0x574F554E44524331
FIELDS = ("tick", "kind", "pixel_id", "event_id", "source", "severity",
          "wound_points", "care_level", "rule", "start", "due", "winning_faces",
          "status", "assessed_tick", "assessment_roll", "health_before",
          "health_after", "restored", "treatment_tick", "provider_id", "wood_paid")
IDENTITY = ("pixel_id", "event_id", "source", "severity", "wound_points", "start")
EPISODE = (*IDENTITY, "care_level", "rule", "due", "winning_faces", "status",
           "assessed_tick", "assessment_roll", "treatment_tick", "provider_id")
NATURAL_DAYS = (3, 7, 14, 30, 60, 90, 180, 270, 365, 730)
NATURAL_FACES = (950, 850, 700, 550, 400, 250, 150, 100, 50, 10)
AID_DAYS = (1, 3, 7, 14, 30, 45, 90, 135, 180, 365)
AID_FACES = (990, 950, 900, 800, 700, 500, 400, 300, 150, 50)


def assessment_face(seed, pixel, event, rule):
    _, a = next_word(seed ^ DOMAIN)
    _, b = next_word(a ^ pixel)
    _, c = next_word(b ^ event)
    state, value = next_word(c ^ rule)
    while value < (1 << 64) % 1000:
        state, value = next_word(state)
    return value % 1000


def policy(severity, rule, level, version):
    if not 1 <= severity <= 10:
        raise ValueError("Invalid recovery severity")
    i = severity-1
    if rule == 1 and level == 0:
        days, faces = NATURAL_DAYS[i], NATURAL_FACES[i]
    elif rule == 2 and (level == 1 or version == "4" and 1 <= level <= 5):
        days, faces = AID_DAYS[i], AID_FACES[i]
        if version == "4":
            faces = min(999, faces + 10*level)
    else:
        raise ValueError("Unsupported paid recovery level or rule")
    return (days*43200+364)//365, faces


def audit(segments, info, prefix):
    version = info.get("recovery_runtime_version")
    if version not in ("3", "4"):
        raise ValueError("Unsupported recovery runtime")
    seed = uint(info["accepted_seed"], "seed", MASK)
    cap = uint(info["active_capacity"], "active capacity")
    if not cap:
        raise ValueError("Invalid recovery capacity")
    active, points = {}, {}
    totals, levels = Counter(), Counter()
    for start, end, folder in segments:
        previous = start
        for raw in rows(folder / f"{prefix}.recovery.csv", FIELDS):
            r = {k: uint(raw[k], k, MASK) for k in FIELDS}
            tick, kind, pixel, event = (r[k] for k in FIELDS[:4])
            if not start < tick <= end or tick < previous or pixel < 3 or not event or not 2 <= r["source"] <= 6 or not 1 <= r["wound_points"] <= 99:
                raise ValueError("Invalid recovery identity or chronology")
            previous = tick
            duration, threshold = policy(r["severity"], r["rule"], r["care_level"], version)
            aided = r["rule"] == 2
            begun = r["treatment_tick"] if aided else r["start"]
            if (not r["start"] or not r["start"] <= begun <= tick or
                    r["due"] != begun+duration or r["winning_faces"] != threshold or
                    (aided and (r["provider_id"] < 3 or r["provider_id"] == pixel)) or
                    (not aided and (r["provider_id"] or r["treatment_tick"]))):
                raise ValueError("Recovery threshold or duration disagrees with paid level")
            state = {k: r[k] for k in EPISODE}
            key = pixel, event
            old = active.get(key)
            if kind != 2 and (r["health_before"] or r["health_after"] or r["restored"]):
                raise ValueError("Non-assessment created health")
            if r["wood_paid"] != int(kind == 4):
                raise ValueError("Paid recovery input mismatch")
            if kind == 1:
                if old is not None or aided or tick != r["start"] or r["status"] != 1 or r["assessed_tick"] or r["assessment_roll"] != 1000:
                    raise ValueError("Invalid natural episode admission")
                owed = points.get(pixel, 0) + r["wound_points"]
                if owed > 99 or (pixel not in points and len(points) >= cap):
                    raise ValueError("Recovery exceeds active episode capacity")
                points[pixel] = owed
                active[key] = state
                totals["admitted"] += 1
            elif kind == 4:
                if (old is None or old["rule"] != 1 or old["status"] not in (1, 3) or not aided or
                        any(r[k] != old[k] for k in IDENTITY) or begun != tick or
                        r["status"] != 1 or r["assessed_tick"] or r["assessment_roll"] != 1000 or
                        (old["status"] == 1 and r["due"] > old["due"])):
                    raise ValueError("Invalid replacement of natural assessment")
                active[key] = state
                totals["treated"] += 1
                levels[str(r["care_level"])] += 1
            elif kind == 2:
                unchanged = tuple(k for k in EPISODE if k not in ("status", "assessed_tick", "assessment_roll"))
                roll = assessment_face(seed, pixel, event, r["rule"])
                success = roll < threshold
                health = r["health_before"]
                restored = r["wound_points"] if success else 0
                if (old is None or old["status"] != 1 or any(r[k] != old[k] for k in unchanged) or
                        tick < r["due"] or r["assessed_tick"] != tick or r["assessment_roll"] != roll or
                        r["status"] != (2 if success else 3) or not 1 <= health <= 100-points.get(pixel, 0) or
                        r["restored"] != restored or r["health_after"] != health+restored):
                    raise ValueError("Recovery D1000 assessment or attributed healing mismatch")
                if success:
                    del active[key]
                    points[pixel] -= r["wound_points"]
                    if not points[pixel]:
                        del points[pixel]
                else:
                    active[key] = state
                totals["recovered" if success else "failed"] += 1
            elif kind == 3:
                if old != state:
                    raise ValueError("Recovery death closure differs from active episode")
                del active[key]
                points[pixel] -= r["wound_points"]
                if not points[pixel]:
                    del points[pixel]
                totals["death_closed"] += 1
            else:
                raise ValueError("Unknown recovery event")
        if any(e["status"] == 1 and e["due"] <= end for e in active.values()):
            raise ValueError("Missing due recovery assessment or closure")
    return {"scope": "actual_logged_episode_transitions", **dict(totals),
            "paid_level_counts": dict(levels), "active_episodes": len(active)}
