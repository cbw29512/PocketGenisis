"""Cross-check independent snapshots and actual probabilistic evidence."""
from collections import Counter
from pathlib import Path
from full_metric_audit_base import *


def check_snapshots(prefix, row):
    tick = number(row, "tick")
    def at(suffix):
        return groups(Path(str(prefix) + suffix))[tick]
    regions = at(".regions.csv")
    equal(sorted({number(r, "biome") for r in regions}), list(range(5)), "biome coverage")
    # Repeated terminal snapshots are allowed only if identical.
    regions = unique(regions, "biome")
    equal(sum(number(r, "tiles") for r in regions), 6000, "map area")
    equal(sum(number(r, "founders") for r in regions), 2, "founders")
    equal(sum(number(r, "mortals") for r in regions), number(row, "living") - 2, "regional population")
    for k in ("food", "water", "wood", "stone", *AGES):
        equal(sum(number(r, k) for r in regions), number(row, k), "regional " + k)
    for r in regions:
        n = number(r, "mortals")
        equal(total(r, AGES), n, "regional age count")
        for k in ("health", "hunger", "thirst", "fatigue"):
            require(number(r, "mortal_" + k + "_sum") <= 100*n, "regional needs")
        equal(total(r, ("clay", "copper", "tin", "iron", "coal", "gold", "silver", "gem")),
              number(r, "ore_units"), "regional ore")
    e = same(at(".ecology.csv"))
    equal(total(e, SPECIES), number(row, "wildlife"), "wildlife")
    for k in ("fish", "fish_births", "fish_deaths", "fish_caught", "hunt_attempts", "hunt_successes"):
        equal(number(e, k), number(row, k), k)
    equal(total(e, ("wild_predation", "wild_hunted", "wild_displaced_deaths", "wild_other_deaths")),
          number(e, "wild_deaths"), "wild deaths")
    equal(total(e, ("fish_water_deaths", "fish_food_deaths")), number(e, "fish_deaths"), "fish deaths")
    equal(total(e, ("fish_singleton_cells", "fish_breeding_cells")), number(e, "fish_occupied_cells"), "fish occupied")
    for r in unique(at(".species.csv"), "species"):
        deaths = total(r, ("predation", "hunted", "displaced", "food_only", "water_only", "both", "unclassified"))
        equal(number(r, "initial") + number(r, "births"),
              number(r, "living") + deaths + number(r, "captured"), "species balance")
        equal(total(r, ("juveniles", "adults")), number(r, "living"), "species age")
        equal(number(r, "living"), number(e, r["species"]), "species snapshot")
    forage = same(at(".forage.csv"))
    equal(total(forage, ("initial", "grown")), total(forage, ("stock", "eaten", "cleared")), "forage ledger")
    s = same(at(".services.csv"))
    mapping = {"cooked_meals": "meals", "cooking_fuel": "cooking_wood", "crop_food": "crop_units",
               "dried_food": "dried_units"}
    for k in ("stored_food", "food_deposited", "food_withdrawn", "food_spoiled", "crop_harvests",
              "livestock_meat", "portable_consumed_food", "portable_consumed_water",
              "portable_spoiled_food", "drying_failed"):
        mapping[k] = k
    for a, b in mapping.items():
        equal(number(s, a), number(row, b), "services " + a)
    if not number(row, "external_archive_count"):
        equal(number(s, "portable_gathered_food"),
              total(s, ("portable_food", "portable_dead_food", "portable_consumed_food", "portable_spoiled_food")),
              "portable food ledger")
        equal(number(s, "portable_gathered_water"),
              total(s, ("portable_water", "portable_dead_water", "portable_consumed_water")), "portable water ledger")
    count = same(at(".building-counts.csv"))
    samples = groups(Path(str(prefix) + ".building-samples.csv")).get(tick, [])
    equal(len(unique(samples, "building_local_id")), number(count, "site_count"), "building count")
    return {k: number(s, k) for k in s}


def same(items):
    require(items and all(r == items[0] for r in items), "conflicting duplicate snapshot")
    return items[0]


def unique(items, key):
    grouped = {}
    for row in items:
        equal(grouped.setdefault(row[key], row), row, f"conflicting {key}")
    return list(grouped.values())


def check_rolls(prefix, roll_stats, counters):
    for r in rows(Path(str(prefix) + ".conception-rolls.csv")):
        faces, wins, roll, ok = (number(r, k) for k in ("total_faces", "winning_faces", "roll_zero_based", "success"))
        require(roll < faces, "family roll out of range")
        equal(ok, int(roll < wins), "family draw outcome")
        roll_stats["conception:" + r["kind"]].add(faces, wins, ok)
    for r in rows(Path(str(prefix) + ".research-rolls.csv")):
        require(number(r, "pixel_id") >= 3, "founder performed research")
        if number(r, "drawn"):
            faces, wins, roll = (number(r, k) for k in ("faces", "winning_faces", "roll_zero_based"))
            require(roll < faces, "research roll out of range")
            roll_stats["research"].add(faces, wins, int(roll < wins))
            roll_stats["research:tech:" + r["technology"]].add(faces, wins, int(roll < wins))
        counters["research_receipts:" + r["event_kind"]] += 1
    for r in rows(Path(str(prefix) + ".disease-rolls.csv")):
        if number(r, "drawn"):
            faces, wins, ok = (number(r, k) for k in ("total_faces", "winning_faces", "success"))
            equal(wins, min(faces, number(r, "base_winning_faces") * number(r, "exposure_modifier_percent") // 100),
                  "disease effective probability")
            roll_stats["disease:" + r["roll_kind"]].add(faces, wins, ok)
        else:
            require(bool(r["skip_reason"]), "unexplained disease skip")
            counters["disease_skip:" + r["skip_reason"]] += 1
    for r in rows(Path(str(prefix) + ".world-events.csv")):
        face = number(r, "roll")
        require(1 <= face <= 1000, "annual world roll")
        counters["world_event:" + r["event"]] += 1
        counters["world_face:" + str(face)] += 1
    for r in rows(Path(str(prefix) + ".buildings.csv")):
        equal(r["building_local_id"], r["started_tick"], "building identity")
        equal(number(r, "tile"), number(r, "y") * 100 + number(r, "x"), "building location")
        counters["building:" + r["event_kind"]] += 1
    for r in rows(Path(str(prefix) + ".disease.csv")):
        counters["disease_event:" + r["event"]] += 1
