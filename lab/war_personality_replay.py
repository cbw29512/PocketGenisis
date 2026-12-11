"""Independent fictional strategic-war receipt replay, not an authority owner."""
from personality_replay import splitmix, event_roll, traits, TRAITS

WAR_FIELDS = {"tick", "event_id", "incident_id", "aggressor", "defender", "chair_id",
              "compact", "willingness_faces", "willingness_roll", "gate_faces", "gate_roll",
              "side_a", "strength_a", "side_b", "strength_b", "roll_a", "roll_b",
              "tie_roll", "winner", "severity", "participants", "wounded", "dead", "survived", "deserted"}
EXPERIENCE_FIELDS = {"personality_sequence", "personality_tick", "personality_impact",
                     "personality_significance", "personality_roll", "personality_trait",
                     "requested_delta", "applied_delta"} | {
                         p + t for p in ("before_", "after_") for t in TRAITS}
PARTICIPANT_FIELDS = {"tick", "event_id", "pixel_id", "organization", "term", "asset_id",
                      "grade", "strength", "condition", "condition_after", "duty_before", "duty_after",
                      "ration_food", "ration_water", "ration_food_until", "ration_water_source_plus_one",
                      "ration_water_burden", "desertion_faces", "desertion_roll", "deserted", "winning_faces", "roll", "severity",
                      "health_before", "health_after", "damage", "outcome"} | EXPERIENCE_FIELDS
WAR_BIT = 1 << 61
LOCAL_TAG = 3 << 62


def require(ok, message):
    if not ok:
        raise ValueError(message)


def bounded(state, faces):
    state, value = splitmix(state)
    while value < (1 << 64) % faces:
        state, value = splitmix(state)
    return state, 1 + value % faces


def resolve(before, die, significance, severe):
    require(0 <= die < 100 and 1 <= significance <= 100, "invalid war experience")
    bounds, cap = ((50, 67, 84, 92, 100), 5) if severe else ((70, 80, 90, 95, 100), 3)
    if die < bounds[0]:
        return before, 6, 0, 0
    band = next(i for i in range(4) if die < bounds[i+1])
    trait = 5 if band < 2 else 1
    magnitude = 1 + (significance-1)*cap//100
    delta = (1 if band in (1, 2) else -1) * (
        1 + (die-bounds[band])*magnitude//(bounds[band+1]-bounds[band]))
    after = list(before)
    after[trait] = min(100, max(0, before[trait]+delta))
    return tuple(after), trait, delta, after[trait]-before[trait]


def contest(seed, incident, a, b, sa, sb):
    if not sa or not sb:
        return 0, 0, 0, a if sa else b
    _, root = splitmix(seed ^ 0x574152434f4e5431)
    _, event = splitmix(root ^ incident)
    _, first = splitmix(event ^ a)
    state, ra = bounded(first ^ b, 1000)
    state, rb = bounded(state, 1000)
    pa, pb = ra*sa, rb*sb
    tie = 0
    if pa == pb:
        _, tie = bounded(state, 2)
    winner = (a if tie == 1 else b) if tie else (a if pa > pb else b)
    return ra, rb, tie, winner


def replay(seed, tick, summaries, participants, live, late):
    """Validate a complete same-tick batch before changing replay state."""
    require(len(summaries) == bool(participants), "missing or extra war summary")
    if not summaries:
        require(not any(int(r["death_cause"]) == 10 for r in late.values()),
                "war death without participation")
        return 0, 0
    h = {key: int(summaries[0][key]) for key in WAR_FIELDS}
    event, incident = h["event_id"], h["incident_id"]
    a, b = h["side_a"], h["side_b"]
    sa, sb = h["strength_a"], h["strength_b"]
    require(tick > 0 and tick % 43200 == 0 and h["tick"] == tick
            and LOCAL_TAG < incident < (LOCAL_TAG | WAR_BIT)
            and event == incident | WAR_BIT and 0 < a < b
            and {a, b} == {h["aggressor"], h["defender"]}
            and 0 <= sa <= ((1 << 64)-1)//1000 and 0 <= sb <= ((1 << 64)-1)//1000
            and (sa if h["aggressor"] == a else sb) > 0
            and h["chair_id"] >= 3 and h["compact"] in (0, 1)
            and 1 <= h["willingness_roll"] <= h["willingness_faces"] <= 99
            and 1 <= h["gate_roll"] <= h["gate_faces"] <= 10
            and 1 <= h["severity"] <= 10 and h["participants"] == len(participants),
            "invalid war summary")
    require(contest(seed, incident, a, b, sa, sb) ==
            tuple(h[k] for k in ("roll_a", "roll_b", "tie_roll", "winner")),
            "war contest replay mismatch")
    seen, assets, dead_ids, staged = set(), set(), set(), []
    strength = {a: 0, b: 0}
    wounded = deserted = 0
    for row in participants:
        x = {key: int(row[key]) for key in PARTICIPANT_FIELDS-EXPERIENCE_FIELDS}
        ident, side = x["pixel_id"], x["organization"]
        require(x["tick"] == tick and x["event_id"] == event and ident in live
                and ident not in seen and side in strength and x["term"] > 0
                and x["asset_id"] > 0 and x["asset_id"] not in assets
                and 0 <= x["grade"] < 10 and 1 <= x["strength"] <= 100
                and 2 <= x["condition"] <= 100 and 1 <= x["health_before"] <= 100,
                "invalid or duplicate war participant")
        require(x["condition_after"] == x["condition"]-1
                and 0 <= x["duty_before"] < (1 << 64)-1
                and x["duty_after"] == x["duty_before"]+1,
                "war equipment or paid duty mismatch")
        require(1 <= x["ration_food"] <= 3 and x["ration_water"] == 1
                and x["ration_food_until"] > tick and x["ration_water_source_plus_one"] > 0
                and x["ration_water_burden"] >= 0, "missing or expired strategic ration")
        seen.add(ident)
        assets.add(x["asset_id"])
        strength[side] += x["strength"]
        person = live[ident]
        faces = roll = severity = 0
        if sa and sb:
            risk = person.current[5]-50
            adjust = (abs(risk)//10) * (-1 if risk < 0 else 1)
            faces = max(1, min(99, h["severity"]*(1 if side == h["winner"] else 2)+adjust))
            _, root = splitmix(seed ^ 0x5741524341533031)
            _, conflict = splitmix(root ^ event)
            state, roll = bounded(conflict ^ ident, 100)
            if roll <= faces:
                _, severity = bounded(state, 10)
        damage = min(x["health_before"], severity*10)
        after = x["health_before"]-damage
        require((x["winning_faces"], x["roll"], x["severity"], x["damage"],
                 x["health_after"], x["outcome"]) ==
                (faces, roll, severity, damage, after, 5 if not after else 4 if damage else 3),
                "war participant dice or health mismatch")
        exit_faces = exit_roll = 0
        if not damage and sa and sb:
            exit_faces = max(1, min(99, h["severity"]*(150-person.current[5])*(150-person.current[1])//10000))
            _, root = splitmix(seed ^ 0x5741524445533031)
            _, conflict = splitmix(root ^ event)
            _, exit_roll = bounded(conflict ^ ident, 100)
        exits = int(bool(exit_roll) and exit_roll <= exit_faces)
        require((x["desertion_faces"], x["desertion_roll"], x["deserted"]) ==
                (exit_faces, exit_roll, exits), "war desertion replay mismatch")
        deserted += exits
        if not after:
            require(ident in late and int(late[ident]["death_cause"]) == 10
                    and int(late[ident]["death_event_id"]) == event
                    and late[ident]["death_event_kind"] == "strategic_warfare"
                    and all(row[k] == "" for k in EXPERIENCE_FIELDS), "war death attribution mismatch")
            dead_ids.add(ident)
            continue
        require(ident not in late, "war survivor recorded dead")
        wounded += bool(damage)
        significance, severe = h["severity"]*10, severity >= 5
        die = event_roll(seed, ident, event)
        developed, trait, delta, applied = resolve(person.current, die, significance, severe)
        fields = dict(personality_sequence=person.sequence+1, personality_tick=tick,
                      personality_impact=int(severe), personality_significance=significance,
                      personality_roll=die, personality_trait=trait,
                      requested_delta=delta, applied_delta=applied)
        require(person.last <= tick and traits(row, "before_") == person.current
                and traits(row, "after_") == developed
                and all(int(row[k]) == v for k, v in fields.items()),
                "war survivor personality replay mismatch")
        staged.append((person, developed, applied))
    require(strength == {a: sa, b: sb} and h["wounded"] == wounded
            and h["dead"] == len(dead_ids) and h["survived"] == len(staged)
            and h["deserted"] == deserted
            and dead_ids == {i for i, r in late.items() if int(r["death_cause"]) == 10},
            "war participant conservation mismatch")
    for person, developed, _ in staged:
        person.current, person.last = developed, tick
        person.sequence += 1
    return len(staged), sum(applied != 0 for _, _, applied in staged)
