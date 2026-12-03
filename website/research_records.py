"""Project the pinned full-profile lab evidence into public Pixel records."""
from website.trial_export import ATTRS, ACTIONS, PURPOSES, CAUSES, uint

TRAITS = ("curiosity", "diligence", "compassion", "creativity", "sociability", "risk_tolerance")
REVISION = "2159261db002c715e3827c31a29a9aa176aad064"


def number(row, key, maximum=100):
    value = uint(row[key])
    if value > maximum:
        raise ValueError(f"Out-of-range {key}")
    return value


def project(row):
    ident, born, tick, cause = (uint(row[k]) for k in
                                ("pixel_id", "birth_tick", "tick", "death_cause"))
    event = row["event"]
    if not ident or born > tick or cause >= len(CAUSES) or event not in ("sample", "birth", "death"):
        raise ValueError("Invalid individual record")
    if bool(cause) != (event == "death") or (ident <= 2 and cause):
        raise ValueError("Invalid death record")
    suffix = f" #{ident}"
    if not row["name_v1"].endswith(suffix):
        raise ValueError("Recorded name identity mismatch")
    name = row["name_v1"][:-len(suffix)]
    attributes = {}
    for key in ATTRS:
        # Exact full-profile effective_score formula, using recorded inputs.
        raw = number(row, key)
        adjustment = int(row["parent_" + key])
        if key in ("endurance", "constitution"):
            adjustment += min(4, uint(row["childhood_meals"]) // 1024)
        percent_key = {"intelligence": "intelligence_age_percent",
                       "perception": "perception_age_percent"}.get(key, "physical_age_percent")
        percent = number(row, percent_key)
        effective = max(0, min(100, raw + adjustment)) * percent // 100
        attributes[key] = {"birth_score": raw, "effective_score": effective}
    action, purpose = uint(row["action"]), uint(row["purpose"])
    p = dict(citizen_id=str(ident), name=name, birth_tick=str(born),
             observed_tick=str(tick), founder_flag=ident <= 2, alive=not cause,
             primary_purpose=PURPOSES[purpose] if purpose < len(PURPOSES) else None,
             activity=ACTIONS[action] if not cause and action < len(ACTIONS) else None,
             attributes=attributes, current_condition={k: number(row, k) for k in
                                                       ("health", "hunger", "thirst", "fatigue")},
             personality={k: number(row, k) for k in TRAITS},
             parents=[str(n) for n in (uint(row["parent1"]), uint(row["parent2"])) if n],
             guardian_id=str(uint(row["guardian"])), accomplishments=None, technology_finds=[])
    if cause:
        p.update(death_tick=str(tick), death_cause=CAUSES[cause])
    return p


def assemble(people, discoveries, stats, world_id):
    tick = stats["tick"]
    if (len(people) != stats["births"] + 2 or sum(p["alive"] for p in people.values()) != stats["living"]
            or set(people) != {str(i) for i in range(1, stats["births"] + 3)}
            or any(p["alive"] and int(p["observed_tick"]) != tick for p in people.values())):
        return None  # population and individual files may flush at different times
    result = []
    events = []
    by_owner = {}
    for tech, event in sorted(discoveries.items()):
        owner = event["pixel_id"]
        if owner not in people:
            raise ValueError("Missing discovery participant")
        eid = str(3 * int(tech) + 1)
        events.append(dict(event_id=eid, tick=event["tick"], type="discovery",
                           technology_id=tech, title=event["technology_name"], subject_ids=[owner]))
        by_owner.setdefault(owner, []).append(eid)
    for ident in sorted(people, key=int):
        original = people[ident]
        p = dict(original, technology_finds=by_owner.get(ident, []))
        if any(parent not in people or int(parent) >= int(ident) or
               int(people[parent]["birth_tick"]) >= int(p["birth_tick"]) for parent in p["parents"]):
            raise ValueError("Invalid ancestry")
        if int(ident) > 2:
            events.append(dict(event_id=str(3 * int(ident)), tick=p["birth_tick"], type="birth",
                               title=p["name"] + " — recorded birth outcome", subject_ids=[ident]))
        if not p["alive"]:
            events.append(dict(event_id=str(3 * int(ident) + 2), tick=p["death_tick"], type="death",
                               title=p["name"] + " — " + p["death_cause"], subject_ids=[ident]))
        result.append(p)
    return dict(schema_version=1, is_test=True, sync_status="research_snapshot",
                world_id=world_id, tick=str(tick), ticks_per_year=str(stats["ticks_per_year"]),
                history_complete=False, identity_history_complete=True,
                research=stats, people=result, events=events)
