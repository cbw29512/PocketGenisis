"""Strict read-only parsing of completed Pocket Genesis lab evidence."""
import csv

MAX_SAFE = (1 << 53) - 1
SPECIES = ("deer", "rabbit", "boar", "cattle", "chicken", "wolf", "bear", "fish")
DEATH_CAUSES = {1: "starvation", 2: "dehydration", 3: "old_age",
                4: "childbirth", 5: "disease", 6: "parental_childbirth"}
HAZARD_CAUSES = {7: "wildlife_deaths", 8: "accident_deaths", 9: "violence_deaths",
                 10: "warfare_deaths", 11: "disaster_deaths"}


# One registry of actually admitted hazard producers. A policy's
# presence is not enough: older physical-only impacts cannot kill.
HAZARD_POLICIES = (
    (7, "wildlife", "predator_runtime_version", ("1", "2"), ("1", "2")),
    (8, "accident", "work_accident_version", ("1", "2", "3", "4"), ("1", "2", "3", "4")),
    (9, "violence", "conflict_runtime_version", ("1", "2", "3", "4", "5"), ("1", "2", "3", "4", "5")),
    (10, "warfare", "strategic_war_evidence_version", ("1",), ("1",)),
    (11, "disaster", "spectrum_impact_version", ("1", "2", "3", "4", "5", "6", "7", "8"),
     ("3", "4", "5", "6", "7", "8")),
)
CONFLICT_OBSERVATION = {"1": "1", "2": "1", "3": "2", "4": "2", "5": "2"}
HAZARD_TABLES = {"wildlife-encounters": 7, "work-accidents": 8, "conflicts": 9, "disaster": 11}


def active_hazard_causes(info):
    active = {}
    for code, name, key, supported, lethal in HAZARD_POLICIES:
        if key in info:
            if info[key] not in supported:
                raise ValueError(f"Unsupported hazard policy version: {key}")
            if info[key] in lethal:
                active[code] = name
    return active


def uint(value, field, maximum=MAX_SAFE):
    if not isinstance(value, str) or not value.isascii() or not value.isdecimal():
        raise ValueError(f"Invalid integer: {field}")
    n = int(value)
    if n > maximum:
        raise ValueError(f"Integer exceeds schema: {field}")
    return n


def rows(path, required):
    with path.open(encoding="utf-8", newline="") as source:
        reader = csv.DictReader(source, strict=True)
        fields = reader.fieldnames or []
        if len(set(fields)) != len(fields) or not set(required) <= set(fields):
            raise ValueError(f"Invalid header: {path.name}")
        previous = -1
        clock = "snapshot_tick" if "snapshot_tick" in fields else "tick"
        for row in reader:
            if None in row or any(v is None for v in row.values()):
                raise ValueError(f"Incomplete row: {path.name}")
            tick = uint(row[clock], clock)
            if tick < previous:
                raise ValueError(f"Out-of-order evidence: {path.name}")
            previous = tick
            yield row


def final_row(path, required, tick=None):
    result = None
    for result in rows(path, ("tick", *required)):
        pass
    if result is None or (tick is not None and uint(result["tick"], "tick") != tick):
        raise ValueError(f"Missing aligned snapshot: {path.name}")
    return result


def metrics(row, keys, optional=()):
    return {key: uint(row[key], key) if key in row else None
            for key in (*keys, *optional)}


def pixel_id(value):
    return str(uint(value, "pixel_id", (1 << 64) - 1))


def biological_age_ticks(person, tick, ticks_per_year=43200):
    return tick - person["birth_tick"] + person.get("initial_age_years", 0) * ticks_per_year


def directory(path, tick, world):
    people = {}
    # Only admit a hazard cause when its authoritative total is present in
    # this profile. Old directory schemas retain their strict six causes.
    causes = {**DEATH_CAUSES, **{k: v for k, v in HAZARD_CAUSES.items() if v in world}}
    genesis = "created" in world
    if genesis != ("genesis_count" in world):
        raise ValueError("Incomplete Genesis population accounting")
    creations = set()
    fields = ("tick", "event", "pixel_id", "name_v1", "namesake_parent_id",
              "parent1", "parent2", "birth_tick", "x", "y", "death_cause")
    if genesis:
        fields += ("genesis_generation_id", "initial_age_years")
    for row in rows(path, fields):
        at = uint(row["tick"], "tick")
        ident = pixel_id(row["pixel_id"])
        name = row["name_v1"]
        born = uint(row["birth_tick"], "birth_tick")
        event = row["event"]
        parents = [pixel_id(row[key]) for key in ("parent1", "parent2")]
        namesake = pixel_id(row["namesake_parent_id"])
        if (ident == "0" or not name.endswith(f" #{ident}") or
                born > at or at > tick or event not in (("sample", "birth", "death", "creation") if genesis else ("sample", "birth", "death")) or
                (namesake != "0" and namesake not in parents)):
            raise ValueError("Invalid Pixel record")
        identity = {"pixel_id": ident, "display_name": name, "parent_ids": parents,
                    "namesake_parent_id": namesake, "birth_tick": born}
        if genesis:
            generation = pixel_id(row["genesis_generation_id"])
            age = uint(row["initial_age_years"], "initial age", 18)
            created = generation != "0"
            if (created and (age != 18 or parents != ["1", "2"] or
                             not 3 <= int(generation) <= int(ident) < int(generation) + 20)
                    or not created and (age != 0 or (ident not in ("1", "2") and parents == ["1", "2"]))
                    or event == "birth" and created or event == "creation" and
                    (not created or at != born or ident in people)):
                raise ValueError("Invalid Genesis origin")
            identity.update(genesis_generation_id=generation, initial_age_years=age,
                            origin="founder_creation" if created else
                                   "founder" if ident in ("1", "2") else "biological_birth")
            if event == "creation":
                creations.add(ident)
        cause = uint(row["death_cause"], "death_cause")
        if (event == "death" and cause not in causes or
                event != "death" and cause != 0):
            raise ValueError("Invalid Pixel death cause")
        old = people.get(ident)
        if old and (old["death_tick"] is not None or
                    any(old[k] != v for k, v in identity.items())):
            raise ValueError("Changed identity or record after death")
        people[ident] = {**identity, "founder": ident in ("1", "2"),
                         "last_observed_tick": at,
                         "death_tick": at if event == "death" else None,
                         "death_cause": cause if event == "death" else None,
                         "location": metrics(row, ("x", "y"))}
    living = [p for p in people.values() if p["death_tick"] is None]
    if (len(living) != world["living"] or len(people) != world["births"] + world.get("created", 0) + 2 or
            len(people) - len(living) != world["deaths"] or
            not {"1", "2"} <= people.keys() or
            any(p["last_observed_tick"] != tick for p in living)):
        raise ValueError("Incomplete Pixel directory")
    counts = dict.fromkeys(causes.values(), 0)
    for p in people.values():
        if p["death_cause"] is not None:
            counts[causes[p["death_cause"]]] += 1
    if any(world.get(key) != value for key, value in counts.items()):
        raise ValueError("Individual death causes do not reconcile with world totals")
    for p in people.values():
        parents = p["parent_ids"]
        if p["founder"]:
            if parents != ["0", "0"] or p["death_tick"] is not None:
                raise ValueError("Invalid founder history")
        elif any(parent not in people or int(parent) >= int(p["pixel_id"]) for parent in parents):
            raise ValueError("Missing parent identity")
    if genesis:
        # Identity-order audit: every branch is exactly twenty created adults;
        # the preceding branch must have no survivors at the new arrival.
        generation = 0
        remaining = 0
        generations = 0
        arrival = 0
        latest_death = 0
        prior_living = False
        for expected, p in enumerate(sorted((p for p in people.values() if not p["founder"]),
                                             key=lambda p: int(p["pixel_id"])), 3):
            if int(p["pixel_id"]) != expected:
                raise ValueError("Noncontiguous mortal identity history")
            group = int(p["genesis_generation_id"])
            if group and not remaining:
                if group != expected or (expected == 3) != (p["birth_tick"] == 0) or prior_living or latest_death > p["birth_tick"]:
                    raise ValueError("Genesis before extinction or invalid generation anchor")
                generation, arrival, remaining = group, p["birth_tick"], 20
                generations += 1
            if not generation or p["birth_tick"] < arrival:
                raise ValueError("Invalid Genesis chronology")
            if remaining:
                if group != generation or p["birth_tick"] != arrival or p["pixel_id"] not in creations:
                    raise ValueError("Incomplete Genesis cohort")
                remaining -= 1
            elif group:
                raise ValueError("Unexpected Genesis cohort member")
            if p["death_tick"] is None:
                prior_living = True
            else:
                latest_death = max(latest_death, p["death_tick"])
        if remaining or not generations or generations != world["genesis_count"] or len(creations) != world["created"] or len(creations) != 20 * generations:
            raise ValueError("Genesis counts do not reconcile")
    return people


def hall_of_fame(path, tick, people, discoveries):
    records = []
    keys = ("snapshot_tick", "category", "pixel_id", "name_v1",
            "event_tick", "age_ticks", "achievement")
    for row in rows(path, keys):
        at = uint(row["snapshot_tick"], "snapshot_tick")
        if at > tick:
            raise ValueError("Future Hall snapshot")
        if at != tick:
            continue
        ident = pixel_id(row["pixel_id"])
        actor = people.get(ident)
        category = row["category"]
        event_tick = uint(row["event_tick"], "event_tick")
        age = uint(row["age_ticks"], "age_ticks") if row["age_ticks"] else None
        if not actor or actor["display_name"] != row["name_v1"] or event_tick > tick:
            raise ValueError("Invalid Hall attribution")
        if category == "first_discovery":
            if age is not None or event_tick < actor["birth_tick"]:
                raise ValueError("Invalid discovery record")
        elif category in ("oldest_living_mortal", "longest_completed_lifespan"):
            expected = tick if category == "oldest_living_mortal" else actor["death_tick"]
            if (actor["founder"] or event_tick != expected or
                    age != biological_age_ticks(actor, event_tick) or
                    (category == "oldest_living_mortal" and actor["death_tick"] is not None)):
                raise ValueError("Invalid longevity record")
        else:
            raise ValueError("Unknown Hall category")
        records.append({"category": category, "pixel_id": ident,
                        "display_name": actor["display_name"], "event_tick": event_tick,
                        "age_ticks": age, "achievement": row["achievement"]})
    first = [r for r in records if r["category"] == "first_discovery"]
    if len(first) != discoveries or len({r["achievement"] for r in first}) != discoveries:
        raise ValueError("Incomplete discovery history")
    for category, completed in (("oldest_living_mortal", False), ("longest_completed_lifespan", True)):
        eligible = [p for p in people.values() if not p["founder"] and
                    (p["death_tick"] is not None) == completed]
        actual = [r for r in records if r["category"] == category]
        best = min(eligible, key=lambda p: (-biological_age_ticks(p, p["death_tick"] if completed else tick), int(p["pixel_id"])), default=None)
        if len(actual) != int(best is not None) or (best and actual[0]["pixel_id"] != best["pixel_id"]):
            raise ValueError("Incorrect longevity ranking")
    return records
