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


def proposal(seed, year, ticks):
    face = bounded(seed, 0x574f524c44443130, year, 1000) + 1
    tick = (year - 1) * ticks + bounded(seed, 0x574f524c44444154, year, ticks) + 1
    conditional = (bounded(seed, 0x535045435452554d, year, 1000) + 1
                   if face <= 10 or face == 1000 else 0)
    if face <= 10:
        band, family = "catastrophic", face
        severity = 3 if conditional <= 10 else 2 if conditional <= 100 else 1
    elif face == 1000:
        band, family, severity = "extraordinary", 16 if conditional <= 10 else 15, 0
    else:
        band, family = (("adverse", 11) if face <= 100 else
                        ("neutral", 12) if face <= 900 else
                        ("favorable", 13) if face <= 989 else ("extraordinary", 14))
        severity = 0
    return dict(year=year, tick=tick, face=face, conditional_face=conditional,
                severity=severity, family=family, band=band)


def verify_event(row, expected, definition, ticks, physical=False):
    for key, value in expected.items():
        if row[key] != str(value):
            raise ValueError(f"spectrum draw mismatch: {key}")
    status = STATUSES[definition["proposal_status"]]
    if physical and expected["family"] == 1 and expected["severity"] == 1:
        status = "mapped_stock"
    duration = int(definition["candidate_duration_years"])
    if (definition["band"] != expected["band"] or row["title"] != definition["title"]
            or row["status"] != status or row["effect_policy_version"] != "2"
            or row["duration_years"] != str(duration)
            or int(row["expires_tick"]) != (expected["tick"] + ticks * duration if duration else 0)
            or any(row[k] != definition[k] for k in RATE_FIELDS)):
        raise ValueError("event does not match versioned catalog")
    if status in ("neutral", "reserved_no_effect", "mapped_stock"):
        if duration or any(int(row[k]) != 100 for k in RATE_FIELDS):
            raise ValueError("neutral or reserved event has physical modifier")
    elif duration != 1 or not any(int(row[k]) != 100 for k in RATE_FIELDS):
        raise ValueError("mapped event lacks rate modifier")
    return status


def run(root, through):
    info = meta(root / "run.meta")
    ticks, seed = int(info["ticks_per_year"]), int(info["accepted_seed"])
    impact_version = info.get("spectrum_impact_version")
    if impact_version not in (None, "1"):
        raise ValueError("Unsupported physical impact policy")
    physical = impact_version == "1"
    width, height = int(info.get("map_width", "100")), int(info.get("map_height", "60"))
    impacts = 0
    stock_loss = Counter()
    if ticks != 43200 or through <= 0 or through % ticks or not int(info["mechanic_bits"]) & (1 << 13):
        raise ValueError("expected completed-year spectrum profile")
    with (root / "event_catalog.csv").open(newline="", encoding="utf-8") as stream:
        catalog = {}
        for row in csv.DictReader(stream):
            face = int(row["face"])
            if (face in catalog or row["effect_policy_version"] != "2"
                    or row["catalog_version"] != "1" or row["probability_ppm"] != "1000"
                    or row["active_in_engine"] != ("0" if row["proposal_status"] == "reserved" else "1")):
                raise ValueError("invalid active spectrum catalog")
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
        with (path / f"seed-{info['requested_seed']}.world-events.csv").open(
                newline="", encoding="utf-8") as stream:
            for row in csv.DictReader(stream):
                expected = proposal(seed, year, ticks)
                if not start < expected["tick"] <= end:
                    raise ValueError("spectrum event outside committed segment")
                status = verify_event(row, expected, catalog[expected["face"]], ticks, physical)
                statuses[status] += 1
                if status == "mapped_stock":
                    expected_impacts[expected["tick"]] = bounded(
                        seed, 0x53504543494d5043, year, width*height)
                bands[expected["band"]] += 1
                year += 1
        if physical:
            # Exactly one physical transaction per admitted event, including
            # zero-stock footprints. Face 1000 may not produce legacy iron.
            with (path / f"seed-{info['requested_seed']}.falls.csv").open(
                    newline="", encoding="utf-8") as stream:
                for row in csv.DictReader(stream):
                    at = int(row["tick"])
                    tile = expected_impacts.pop(at, None)
                    if (tile is None or row["kind"] != "3" or
                            (int(row["x"]), int(row["y"])) != (tile % width, tile // width) or
                            int(row["meteoritic_iron_delivered"])):
                        raise ValueError("Unscheduled physical impact or legacy reward")
                    for field in ("food_lost", "wood_lost"):
                        n = int(row[field])
                        if not 0 <= n <= 13*32767:
                            raise ValueError("Impact loss outside bounded footprint")
                        stock_loss[field] += n
                    impacts += 1
            if expected_impacts:
                raise ValueError("Missing admitted physical impact")
        previous = end
    if previous != through or year - 1 != through // ticks:
        raise ValueError("missing or duplicate annual events")
    return {"checkpoint_tick": through, "events": year - 1,
            "statuses": dict(statuses), "bands": dict(bands),
            "scope": ("seeded_chronology_and_bounded_stock_receipts" if physical
                      else "seeded_chronology_and_catalog_semantics_not_physical_effects"),
            **({"physical_impacts": impacts, "stock_losses": dict(stock_loss)} if physical else {})}


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(run(Path(sys.argv[1]), int(sys.argv[2])), sort_keys=True))
    except (OSError, KeyError, TypeError, ValueError, IndexError):
        LOG.exception("Spectrum chronology rejected")
        raise SystemExit(1)
