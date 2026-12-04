"""Independent catalog, geography and individual lifetime checks."""
from collections import Counter
from full_metric_audit_base import *


def catalog(folder):
    entries = []
    for r in rows(folder / "event_catalog.csv"):
        if r["record_type"] == "event":
            faces = number(r, "faces")
            equal(number(r, "probability_ppm"), faces * 1000, "world event probability")
            entries.extend([r] * faces)
    equal(len(entries), 1000, "legacy catalog faces")
    proposals = list(rows(folder / "event_spectrum_proposals.csv"))
    equal([number(r, "face") for r in proposals], list(range(1, 1001)), "proposal face identity")
    equal(len({r["title"] for r in proposals}), 1000, "proposal titles")
    equal(sum(number(r, "probability_ppm") for r in proposals), 1000000, "proposal probabilities")
    equal(Counter(r["band"] for r in proposals),
          Counter(catastrophic=10, adverse=90, neutral=800, favorable=89, extraordinary=11),
          "proposal bands")
    require(all(number(r, "active_in_engine") == 0 for r in proposals), "shadow catalog claims active effect")
    return entries


def check_annual_event(prefix, start, end, entries):
    events = list(rows(Path(str(prefix) + ".world-events.csv")))
    equal(len(events), 1, "one annual world event")
    e = events[0]
    face = number(e, "roll")
    require(1 <= face <= 1000, "world event face")
    selected = entries[face - 1]
    equal(number(e, "tick"), number(end, "world_event_tick"), "event tick")
    require(number(start, "tick") < number(e, "tick") <= number(end, "tick"), "event calendar")
    equal(number(e, "year"), number(end, "year"), "event year")
    equal(face - 1, number(end, "world_event_roll"), "event raw roll")
    equal(e["selected_candidate"], selected["id"], "selected catalog outcome")
    equal(e["selected_candidate"], end["world_event_selected"], "annual selected outcome")
    equal(e["event"], end["world_event_outcome"], "annual effective outcome")
    equal(e["enabled"], selected["enabled"], "enabled flag")
    equal(end["world_event_evaluated"], "1", "event evaluation")
    equal(number(e, "duration_years"), number(selected, "duration_years"), "event duration")
    return selected["effective_category"]


def check_land(prefix, start, config):
    width, height = int(config["map_width"]), int(config["map_height"])
    seen = set()
    totals = Counter()
    for r in rows(Path(str(prefix) + ".land.csv")):
        x, y = number(r, "x"), number(r, "y")
        require(x < width and y < height and (x, y) not in seen, "invalid/duplicate tile")
        seen.add((x, y))
        for k in ("food", "water", "wood", "stone"):
            totals[k] += number(r, k)
        require(number(r, "biome") < 5, "invalid biome")
    equal(len(seen), width * height, "land coverage")
    for k, value in totals.items():
        equal(value, number(start, k), "start land " + k)


def individual_metrics(path, end):
    latest = {}
    for r in rows(path):
        ident = number(r, "pixel_id")
        require(0 <= number(r, "x") < 100 and 0 <= number(r, "y") < 60, "Pixel location")
        for k in ("health", "hunger", "thirst", "fatigue", "reproductive_drive"):
            require(number(r, k) <= 100, "Pixel need " + k)
        if ident >= 3:
            for k in ("STR", "DEX", "CON", "INT", "WIS", "CHA"):
                require(3 <= number(r, k) <= 18, "mortal aptitude " + k)
        latest[ident] = r
    deaths = []
    for ident, row in sorted(latest.items()):
        if row["event"] == "death":
            deaths.append({"id": ident, "parent1": number(row, "parent1"),
                           "parent2": number(row, "parent2"),
                           "age_years": (number(row, "tick") - number(row, "birth_tick")) / YEAR,
                           "cause_id": number(row, "death_cause")})
    return {"dead": deaths, "mean_age_at_death": sum(d["age_years"] for d in deaths)/len(deaths) if deaths else None,
            "living_mortals": [{"id": i, "parent1": number(r, "parent1"), "parent2": number(r, "parent2"),
                                "age_years": (end-number(r, "birth_tick"))/YEAR}
                               for i, r in sorted(latest.items()) if i>=3 and r["event"]!="death"]}
