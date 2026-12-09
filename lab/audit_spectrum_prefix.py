"""Check spectrum v2 chronology against seeded draws in a runner-verified prefix.

This is an offline semantic audit, not checkpoint authentication or proof
that a mapped rate produced a physical effect.
"""
import csv
import json
import logging
import sys
from collections import Counter
from pathlib import Path

from audit_personality_prefix import meta
from personality_replay import splitmix

LOG = logging.getLogger(__name__)
RATE_FIELDS = ("food_percent", "water_percent", "wood_percent",
               "fish_births_percent", "wild_births_percent",
               "disease_exposure_percent", "winter_forage_percent",
               "summer_evaporation_percent", "livestock_births_percent")
STATUSES = {"reserved": "reserved_no_effect", "neutral": "neutral",
            "mapped_candidate": "mapped_rate"}


def bounded(seed, domain, year, limit):
    # Reuse the independent SplitMix64 implementation; rejection matches
    # core/rng.hpp without using the event records to determine the draw.
    _, root = splitmix(seed ^ domain)
    state, value = splitmix(root ^ year)
    while value < (1 << 64) % limit:
        state, value = splitmix(state)
    return value % limit


def proposal(seed, year, ticks, policy="2"):
    face = bounded(seed, 0x574f524c44443130, year, 1000) + 1
    tick = (year - 1) * ticks + bounded(seed, 0x574f524c44444154, year, ticks) + 1
    d10 = policy in ("4", "5", "6", "7", "8", "9")
    special = (face <= 100 or face >= 901) if d10 else (face <= 10 or face == 1000)
    conditional = (bounded(seed, 0x535045435452554d, year, 10 if d10 else 1000) + 1
                   if special else 0)
    if face <= 10:
        band, family = "catastrophic", face
        severity = (bounded(seed, 0x455854494e435431, year, 10)+1
                    if conditional == 10 else 0) if d10 else (
                    3 if conditional <= 10 else 2 if conditional <= 100 else 1)
    elif face == 1000:
        band, family, severity = "extraordinary", 16 if (conditional == 10 if d10 else conditional <= 10) else 15, conditional if d10 else 0
    else:
        band, family = (("adverse", 11) if face <= 100 else
                        ("neutral", 12) if face <= 900 else
                        ("favorable", 13) if face <= 989 else ("extraordinary", 14))
        severity = conditional if d10 else 0
    result = dict(year=year, tick=tick, face=face, conditional_face=conditional,
                  severity=severity, family=family, band=band)
    if d10:
        result["severity_face"] = severity if face <= 10 else 0
    return result


# Independent contract for the new partial catastrophic rate effects.
# Do not derive these from an English title or trust the exported catalog.
CATASTROPHIC_RATES = {
    2: {"food_percent": 95, "wood_percent": 95, "winter_forage_percent": 95},
    6: {"food_percent": 95, "water_percent": 95, "wood_percent": 95,
        "winter_forage_percent": 95, "summer_evaporation_percent": 105},
    7: {"food_percent": 95, "winter_forage_percent": 95, "livestock_births_percent": 95},
    9: {"fish_births_percent": 95, "wild_births_percent": 95, "livestock_births_percent": 95},
}


def verify_catastrophic_catalog(definition, face, policy):
    if face <= 10:
        changes = CATASTROPHIC_RATES.get(face, {}) if policy in ("3", "4", "5", "6", "7", "8", "9") else {}
    elif face in range(19, 95, 15) or face == 990:
        # Independently enforce the added policy-v5 producer bindings.
        changes = ({"food_percent": 105} if face == 990 else
                   {"food_percent": 95, "water_percent": 95}) if policy in ("5", "6", "7", "8", "9") else {}
    elif face in range(18, 94, 15):
        changes = {"wood_percent": 95} if policy == "9" else {}
    else:
        return
    timed = bool(changes) or (face == 10 and policy in ("8", "9"))
    mapped = timed or (policy == "9" and face in (1, 4, 5, 8))
    if (definition["proposal_status"] != ("mapped_candidate" if mapped else "reserved")
            or definition["candidate_duration_years"] != ("1" if timed else "0")
            or any(definition[k] != str(changes.get(k, 100)) for k in RATE_FIELDS)):
        raise ValueError("Catastrophic rate contract mismatch")


def verify_event(row, expected, definition, ticks, physical=False, disaster=False, expanded=False,
                 policy="2"):
    for key, value in expected.items():
        if row[key] != str(value):
            raise ValueError(f"spectrum draw mismatch: {key}")
    verify_catastrophic_catalog(definition, expected["face"], policy)
    status = STATUSES[definition["proposal_status"]]
    d10 = policy in ("4", "5", "6", "7", "8", "9")
    show = d10 and expected["face"] <= 10 and not expected["severity"]
    if show:
        status = "catastrophic_show"
    if physical and expected["family"] == 1 and (d10 and not show or expected["severity"] == 1 or
                                                   expanded and expected["severity"] == 2):
        status = "mapped_stock"
    if disaster and expected["family"] == 1 and expected["severity"] == (10 if d10 else 3):
        status = "mapped_disaster"
    if policy in ("7", "8", "9") and physical and expected["family"] == 8 and not show:
        status = "mapped_stock"
    if policy in ("6", "7", "8", "9") and expected["family"] in (4, 5) and not show:
        status = "mapped_disease"
    if policy in ("8", "9") and expected["family"] == 10 and not show:
        status = "mapped_collapse"
    duration = 0 if show else int(definition["candidate_duration_years"])
    def rate(k):
        if show:
            return "100"
        base = int(definition[k])
        # Catalog midpoint deviations are exact multiples of five.
        return str(100+(base-100)*expected["severity"]//5) if d10 and expected["conditional_face"] else str(base)
    if (definition["band"] != expected["band"] or row["title"] != definition["title"]
            or row["status"] != status or row["effect_policy_version"] != policy
            or row["duration_years"] != str(duration)
            or int(row["expires_tick"]) != (expected["tick"] + ticks * duration if duration else 0)
            or any(row[k] != rate(k) for k in RATE_FIELDS)):
        raise ValueError("event does not match versioned catalog")
    if status in ("neutral", "reserved_no_effect", "mapped_stock", "mapped_disaster", "catastrophic_show", "mapped_disease"):
        if duration or any(int(row[k]) != 100 for k in RATE_FIELDS):
            raise ValueError("neutral or reserved event has physical modifier")
    elif status == "mapped_collapse":
        if duration != 1 or any(int(row[k]) != 100 for k in RATE_FIELDS):
            raise ValueError("Invalid institutional collapse window")
    elif duration != 1 or not any(int(row[k]) != 100 for k in RATE_FIELDS):
        raise ValueError("mapped event lacks rate modifier")
    return status


def impact_scope(severity, d10=False):
    if not d10:
        return severity
    if not 1 <= severity <= 10:
        raise ValueError("Invalid D10 impact severity")
    return 3 if severity == 10 else 2 if severity >= 5 else 1


def impact_percent(severity, d10=False):
    return severity*5 if d10 else 50


def footprint_tiles(center, width, height, severity, d10=False):
    """Independent canonical footprint, using the existing 10-tile regions."""
    if width <= 0 or height <= 0 or not 0 <= center < width*height:
        raise ValueError("Invalid impact geometry")
    cx, cy = center % width, center // width
    severity = impact_scope(severity, d10)
    if severity == 3:
        return range(width*height)
    if severity == 2:
        x0, y0 = cx//10*10, cy//10*10
        return [y*width+x for y in range(y0, min(height, y0+10))
                for x in range(x0, min(width, x0+10))]
    if severity != 1:
        raise ValueError("Invalid impact severity")
    return [y*width+x for y in range(max(0, cy-2), min(height, cy+3))
            for x in range(max(0, cx-2), min(width, cx+3))
            if abs(x-cx)+abs(y-cy) <= 2]


def verify_tiles(rows, center, width, height, eden, food, wood, severity=1, d10=False):
    """Exact footprint, protected Eden, and actual half-stock debits."""
    expected = footprint_tiles(center, width, height, severity, d10)
    percent = impact_percent(severity, d10)
    if len(rows) != len(expected) or any(int(r["tile"]) != tile for r, tile in zip(rows, expected)):
        raise ValueError("Incomplete or duplicate impact footprint")
    totals = [0, 0]
    for row, tile in zip(rows, expected):
        protected = tile == eden
        if row["protected"] != str(int(protected)):
            raise ValueError("Impact sanctuary protection mismatch")
        for i, stock in enumerate(("food", "wood")):
            before, after = int(row[stock+"_before"]), int(row[stock+"_after"])
            if not 0 <= after <= before <= 65535 or after != before-(0 if protected else before*percent//100):
                raise ValueError("Invalid impact tile stock debit")
            totals[i] += before-after
    if totals != [food, wood]:
        raise ValueError("Impact aggregate differs from physical tile debits")


def founder_tile(path, tick, width, height):
    # Founder location is the existing single-tile sanctuary owner.
    founders = {}
    with path.open(newline="", encoding="utf-8") as stream:
        for row in csv.DictReader(stream):
            at = int(row["tick"])
            if at > tick:
                break
            if at == tick and row["event"] == "sample" and row["pixel_id"] in ("1", "2"):
                x, y = int(row["x"]), int(row["y"])
                if not 0 <= x < width or not 0 <= y < height:
                    raise ValueError("Invalid founder location")
                founders[row["pixel_id"]] = y*width+x
                if len(founders) == 2:
                    break
    if set(founders) != {"1", "2"} or founders["1"] != founders["2"]:
        raise ValueError("Missing single-tile sanctuary boundary")
    return founders["1"]


def run(root, through):
    info = meta(root / "run.meta")
    ticks, seed = int(info["ticks_per_year"]), int(info["accepted_seed"])
    impact_version = info.get("spectrum_impact_version")
    if impact_version not in (None, "1", "2", "3", "4", "5", "6", "7", "8"):
        raise ValueError("Unsupported physical impact policy")
    physical = impact_version in ("1", "2", "3", "4", "5", "6", "7", "8")
    tile_evidence = impact_version in ("2", "3", "4", "5", "6", "7", "8")
    disaster = impact_version in ("3", "4", "5", "6", "7", "8")
    cohort_evidence = impact_version in ("4", "5", "6", "7", "8")
    expanded = impact_version in ("5", "6", "7", "8")
    environment = impact_version in ("6", "7", "8")
    # Existing unified v6 history with v2 rates remains readable. Bind the
    # selected catalog revision to every chronological row below.
    policy = None
    declared_policy = info.get("spectrum_rate_policy_version", "2")
    if (declared_policy not in ("2", "3", "4", "5", "6", "7", "8", "9") or declared_policy == "3" and not environment
            or (declared_policy in ("4", "5", "6")) != (impact_version == "7")
            or (declared_policy in ("7", "8", "9")) != (impact_version == "8")):
        raise ValueError("Unsupported declared spectrum rate policy")
    d10 = declared_policy in ("4", "5", "6", "7", "8", "9")
    huts = {}
    collapse_stores, collapse_councils = {}, {}
    collapse_checks = 0
    shelter_damage = 0
    disaster_rows = disaster_deaths = 0
    width, height = int(info.get("map_width", "100")), int(info.get("map_height", "60"))
    impacts = 0
    stock_loss = Counter()
    if ticks != 43200 or through <= 0 or through % ticks or not int(info["mechanic_bits"]) & (1 << 13):
        raise ValueError("expected completed-year spectrum profile")
    with (root / "event_catalog.csv").open(newline="", encoding="utf-8") as stream:
        catalog = {}
        for row in csv.DictReader(stream):
            face = int(row["face"])
            if policy is None:
                policy = row["effect_policy_version"]
                if policy != declared_policy:
                    raise ValueError("Unsupported spectrum rate policy")
            if (face in catalog or row["effect_policy_version"] != policy
                    or row["catalog_version"] != "1" or row["probability_ppm"] != "1000"
                    or row["active_in_engine"] != ("0" if row["proposal_status"] == "reserved" else "1")):
                raise ValueError("invalid active spectrum catalog")
            verify_catastrophic_catalog(row, face, policy)
            catalog[face] = row
    if set(catalog) != set(range(1, 1001)):
        raise ValueError("incomplete spectrum catalog")
    segments = []
    for path in (root / "segments").glob("*.segment"):
        data = meta(path / "segment.meta")
        start, end = int(data["start_tick"]), int(data["end_tick"])
        if end > through:
            continue
        for key in ("requested_seed", "accepted_seed", "source_revision", "profile_identity",
                    "rules_id", "mechanic_bits", "cadence"):
            if data[key] != info[key]:
                raise ValueError("foreign spectrum segment")
        segments.append((start, end, path))
    previous, year = 0, 1
    statuses, bands = Counter(), Counter()
    for start, end, path in sorted(segments):
        if start != previous or not start < end <= through:
            raise ValueError("noncontiguous spectrum history")
        expected_impacts = {}
        expected_disasters = {}
        with (path / f"seed-{info['requested_seed']}.world-events.csv").open(
                newline="", encoding="utf-8") as stream:
            for row in csv.DictReader(stream):
                expected = proposal(seed, year, ticks, policy)
                if not start < expected["tick"] <= end:
                    raise ValueError("spectrum event outside committed segment")
                status = verify_event(row, expected, catalog[expected["face"]], ticks, physical, disaster, expanded, policy)
                if status == "mapped_disaster":
                    expected_disasters[expected["tick"]] = year
                statuses[status] += 1
                if status == "mapped_stock" or expanded and status == "mapped_disaster":
                    expected_impacts[expected["tick"]] = (bounded(
                        seed, 0x53504543494d5043, year, width*height), expected["severity"])
                bands[expected["band"]] += 1
                year += 1
        if policy in ("8", "9"):
            from audit_civilization_collapse import segment as collapse_segment
            collapse_checks += collapse_segment(path, f"seed-{info['requested_seed']}", start, end,
                seed, width, height, ticks, collapse_stores, collapse_councils)
        if physical:
            receipts = {}
            if tile_evidence:
                with (path / f"seed-{info['requested_seed']}.impact-stock.csv").open(
                        newline="", encoding="utf-8") as stream:
                    reader = csv.DictReader(stream)
                    fields = ["tick", "tile", "protected", "food_before",
                              "food_after", "wood_before", "wood_after"]
                    if environment:
                        fields += ["forage_before", "forage_after"]
                    if reader.fieldnames != fields:
                        raise ValueError("Missing impact stock evidence schema")
                    for row in reader:
                        at = int(row["tick"])
                        if at not in expected_impacts:
                            raise ValueError("Unexpected impact tile debit")
                        batch = receipts.setdefault(at, [])
                        tile, severity = expected_impacts[at]
                        limit = len(footprint_tiles(tile, width, height, severity, d10))
                        if len(batch) >= limit:
                            raise ValueError("Oversized impact footprint")
                        batch.append(row)
                eden = (founder_tile(path / f"seed-{info['requested_seed']}.pixels.csv",
                                     start, width, height) if expected_impacts or expected_disasters else None)
            if environment:
                from audit_spectrum_environment import segment as audit_environment
                forage, damage = audit_environment(path, f"seed-{info['requested_seed']}",
                    start, end, expected_impacts, receipts, eden, width, height, huts, d10)
                stock_loss["forage_lost"] += forage
                shelter_damage += damage
            # Exactly one physical transaction per admitted event, including
            # zero-stock footprints. Face 1000 may not produce legacy iron.
            with (path / f"seed-{info['requested_seed']}.falls.csv").open(
                    newline="", encoding="utf-8") as stream:
                for row in csv.DictReader(stream):
                    at = int(row["tick"])
                    impact = expected_impacts.pop(at, None)
                    if impact is None:
                        raise ValueError("Unscheduled physical impact")
                    tile, severity = impact
                    if (row["kind"] != "3" or
                            (int(row["x"]), int(row["y"])) != (tile % width, tile // width) or
                            int(row["meteoritic_iron_delivered"])):
                        raise ValueError("Unscheduled physical impact or legacy reward")
                    for field in ("food_lost", "wood_lost"):
                        n = int(row[field])
                        if not 0 <= n <= len(footprint_tiles(tile, width, height, severity, d10))*(65535*impact_percent(severity, d10)//100):
                            raise ValueError("Impact loss outside bounded footprint")
                        stock_loss[field] += n
                    if tile_evidence:
                        verify_tiles(receipts.pop(at, []), tile, width, height, eden,
                                     int(row["food_lost"]), int(row["wood_lost"]), severity, d10)
                    impacts += 1
            if receipts:
                raise ValueError("Unmatched impact tile receipts")
            if expected_impacts:
                raise ValueError("Missing admitted physical impact")
        if disaster:
            from audit_disaster import segment as disaster_segment
            n, deaths = disaster_segment(path, f"seed-{info['requested_seed']}", seed,
                                           expected_disasters, eden, width, height,
                                           ticks if cohort_evidence else None, start)
            disaster_rows += n
            disaster_deaths += deaths
        previous = end
    if previous != through or year - 1 != through // ticks:
        raise ValueError("missing or duplicate annual events")
    return {"checkpoint_tick": through, "events": year - 1,
            "statuses": dict(statuses), "bands": dict(bands), "rate_policy_version": policy,
            "scope": ("seeded_chronology_tile_debits_and_disaster_roll_archive_reconciliation" if disaster else
                      "seeded_chronology_and_exact_tile_debits" if tile_evidence else
                      "seeded_chronology_and_bounded_stock_receipts" if physical
                      else "seeded_chronology_and_catalog_semantics_not_physical_effects"),
            **({"collapse_authority_checks": collapse_checks} if policy in ("8", "9") else {}),
            **({"physical_impacts": impacts, "stock_losses": dict(stock_loss)} if physical else {}),
            **({"shelter_condition_lost": shelter_damage} if environment else {}),
            **({"disaster_receipts": disaster_rows, "disaster_fatalities": disaster_deaths} if disaster else {})}


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(run(Path(sys.argv[1]), int(sys.argv[2])), sort_keys=True))
    except (OSError, KeyError, TypeError, ValueError, IndexError):
        LOG.exception("Spectrum chronology rejected")
        raise SystemExit(1)
