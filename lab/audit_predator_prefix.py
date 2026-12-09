"""Independently replay the MVP wilderness pilot's actual recorded dice.

This verifies recorded exposure, not unrecorded positions or animal counts.
The engine manifest/checkpoint must already have been verified by the runner.
"""
from collections import Counter
from observatory_evidence import rows, uint, pixel_id

MASK = (1 << 64) - 1
DOMAIN = 0x5052454452554E31
FIELDS = ("tick", "pixel_id", "event_id", "x", "y", "health_before", "health_after",
          "risk", *(f"animals_{i}" for i in range(7)), "gate", "winning_faces",
          "species_ticket", "category_roll", "species", "encounter_kind",
          "attack_roll", "escape_roll", "damage_roll", "attack_threshold_bp",
          "escape_threshold_bp", "damage", "outcome")


def next_word(state):
    state = (state + 0x9E3779B97F4A7C15) & MASK
    z = state
    z = ((z ^ (z >> 30)) * 0xBF58476D1CE4E5B9) & MASK
    z = ((z ^ (z >> 27)) * 0x94D049BB133111EB) & MASK
    return state, z ^ (z >> 31)


def draws(seed, ident, tick):
    _, a = next_word(seed ^ DOMAIN)
    _, b = next_word(a ^ ident)
    state = b ^ tick
    while True:
        faces = yield
        state, value = next_word(state)
        threshold = (1 << 64) % faces
        while value < threshold:
            state, value = next_word(state)
        yield value % faces


def replay(r, seed, policy="1"):
    rng = draws(seed, r["pixel_id"], r["tick"])
    def die(faces):
        next(rng)
        return rng.send(faces)
    animals = [r[f"animals_{i}"] for i in range(7)]
    health = r["health_before"]
    if not 1 <= health <= 100 or r["risk"] > 100 or max(animals) > 64 or not sum(animals):
        raise ValueError("Invalid predator exposure")
    gate = die(1000)
    expected = dict(gate=gate, winning_faces=sum(animals), species_ticket=65535,
                    category_roll=100, species=7, encounter_kind=1,
                    attack_roll=1000, escape_roll=1000, damage_roll=1000,
                    attack_threshold_bp=0, escape_threshold_bp=0,
                    damage=0, outcome=0, health_after=health)
    if policy == "2":
        expected.update(severity_roll=0, detail_roll=0)
    if gate < sum(animals):
        ticket, category = die(sum(animals)), die(100)
        k, remaining = 0, ticket
        while remaining >= animals[k]:
            remaining -= animals[k]
            k += 1
        if category < 15:
            kind = 7 if k in (2,3,5,6) else 5
        elif category < 25:
            kind = 6
        elif category < 35:
            kind = 8 if k < 5 else 5
        elif category < 45:
            kind = 5
        elif category < 65:
            kind = 2
        elif category < 75:
            kind = 9
        elif category < 85:
            kind = 3
        elif category < 95:
            kind = 4
        elif category < 99:
            kind = 10 if k in (1,3,4,5) else 4
        else:
            kind = 11
        expected.update(species_ticket=ticket, category_roll=category, species=k,
                        encounter_kind=kind)
        if kind == 7 and k in (5,6):
            attack, escape = die(1000), die(1000)
            damage = die(1000) if policy == "1" else 1000
            attack_bp = min(10000, 5000*(100+25*(min(animals[k],5)-1))//100)
            escape_bp = 2500+50*(100-r["risk"])
            expected.update(attack_roll=attack, escape_roll=escape, damage_roll=damage,
                            attack_threshold_bp=attack_bp, escape_threshold_bp=escape_bp)
            if attack*10 >= attack_bp:
                expected["outcome"] = 2
            elif escape*10 < escape_bp:
                expected["outcome"] = 3
            else:
                if policy == "2":
                    severity, detail = die(10)+1, die(100)+1
                    damage = (severity-1)*100+detail-1
                    expected.update(severity_roll=severity, detail_roll=detail, damage_roll=damage)
                low, high = (20,100) if k == 6 else (10,60)
                hit = min(health, low+(high-low+1)*damage//1000)
                expected.update(damage=hit, health_after=health-hit,
                                outcome=4 if health>hit else 5)
    if "injury_severity" in r:
        expected["injury_severity"] = 1 + expected["damage_roll"]//100 if expected["damage"] else 0
    if any(r[k] != v for k,v in expected.items()):
        raise ValueError("Predator dice or outcome mismatch")
    return expected


def audit(info, segments, prefix, people):
    policy = info.get("predator_runtime_version")
    if policy not in ("1", "2") or info["ticks_per_year"] != "43200":
        raise ValueError("Missing predator policy identity")
    seed = uint(info["accepted_seed"], "accepted seed", MASK)
    cap = uint(info["active_capacity"], "active capacity")
    width, height = (uint(info[k], k) for k in ("map_width","map_height"))
    if not cap or not width or not height:
        raise ValueError("Invalid predator profile")
    identities = {p["id"]:p for p in people}
    fatalities = {(p["id"],p["last"]) for p in people if p["dead"] and p["cause"] == 7}
    seen, last_year, totals = set(), {}, Counter()
    version = info.get("injury_severity_evidence_version")
    if version not in (None, "1"):
        raise ValueError("Unsupported injury severity evidence")
    fields = FIELDS + (("injury_severity",) if version == "1" else ())
    if policy == "2":
        fields += ("severity_roll", "detail_roll")
    severities = Counter()
    for start,end,folder in segments:
        previous_event = 0
        for raw in rows(folder/f"{prefix}.wildlife-encounters.csv", fields):
            r = {k:uint(raw[k], k, MASK) for k in fields}
            tick, ident, event = r["tick"], r["pixel_id"], r["event_id"]
            person = identities.get(ident)
            year = (tick-1)//43200
            if (not start < tick <= end or tick%600 or ident < 3 or person is None or
                    not person["birth"] <= tick <= person["last"] or
                    (tick-1)%43200//600 != (seed%72+ident%72+year%72+17)%72 or
                    last_year.get(ident) == year or not tick*cap < event <= (tick+1)*cap or
                    event <= previous_event or r["x"]>=width or r["y"]>=height):
                raise ValueError("Invalid or duplicate wildlife opportunity")
            last_year[ident] = year
            previous_event = event
            replay(r, seed, policy)
            if r.get("injury_severity"):
                severities[str(r["injury_severity"])] += 1
            totals["opportunities"] += 1
            totals["gate_winning_faces"] += r["winning_faces"]
            totals["encounters"] += int(r["gate"]<r["winning_faces"])
            totals["predator_threats"] += int(r["attack_roll"]<1000)
            totals["attacks"] += int(r["outcome"] in (3,4,5))
            totals["escapes"] += int(r["outcome"]==3)
            totals["injuries"] += int(r["outcome"]==4)
            totals["fatalities"] += int(r["outcome"]==5)
            totals["damage"] += r["damage"]
            if r["outcome"]==5:
                seen.add((ident,tick))
    if seen!=fatalities:
        raise ValueError("Wildlife receipts do not match archived fatalities")
    return dict(**{k:totals[k] for k in ("opportunities","gate_winning_faces","encounters",
                    "predator_threats","attacks","escapes","injuries","fatalities","damage")},
                expected_encounters=totals["gate_winning_faces"]/1000,
                scope="recorded_wilderness_exposure_only",
                **({"injury_severity_counts": {str(i): severities[str(i)] for i in range(1,11)}} if version == "1" else {}))
