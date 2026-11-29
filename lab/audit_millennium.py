"""Read-only audit of completed lab runs. Capacity stops are not completions."""
import argparse
import csv
import json
import logging
from collections import Counter
from pathlib import Path

LOG = logging.getLogger("millennium-audit")
CORE = ("endurance", "perception", "constitution", "strength", "intelligence")
CAUSES = ("starvation", "dehydration", "old_age", "childbirth", "disease",
          "parental_childbirth")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def final_row(path):
    row = None
    with path.open(newline="") as source:
        for row in csv.DictReader(source):
            pass
    require(row is not None, f"Empty CSV: {path}")
    return row


def audit_people(path, end, births, deaths, year):
    latest = {}
    immutable = {}
    with path.open(newline="") as source:
        for row in csv.DictReader(source):
            ident, tick, birth = (int(row[k]) for k in ("pixel_id", "tick", "birth_tick"))
            require(ident > 0 and 0 <= birth <= tick <= end, "Invalid identity or tick")
            raw = (birth, row["parent1"], row["parent2"],
                   *(row.get(k, "") for k in CORE))
            require(immutable.setdefault(ident, raw) == raw, f"Changed core: {ident}")
            prior = latest.get(ident)
            require(prior is None or (prior["event"] != "death" and
                    int(prior["tick"]) <= tick), f"Invalid event order: {ident}")
            require(row["event"] in ("birth", "death", "sample"), "Unknown event")
            latest[ident] = row
    require(len(latest) == births + 2 and 1 in latest and 2 in latest,
            "Missing lifetime identities")
    require(set(latest) == set(range(1, births + 3)), "Identity gap")
    dead = [r for r in latest.values() if r["event"] == "death"]
    require(len(dead) == deaths, "Death count mismatch")
    live = [r for r in latest.values() if r["event"] != "death"]
    require(all(int(r["tick"]) == end for r in live), "Missing terminal snapshot")
    for ident in (1, 2):
        row = latest[ident]
        require(row["event"] != "death" and int(row["health"]) > 0,
                "Founder lost")
        for key in ("physical_age_percent", "perception_age_percent",
                    "intelligence_age_percent"):
            require(key not in row or int(row[key]) == 100, "Founder age penalty")
    cohorts = {}
    for age in (2, 18, 55, 70):
        threshold = age * year
        eligible = [r for ident, r in latest.items()
                    if ident > 2 and end - int(r["birth_tick"]) >= threshold]
        reached = sum(int(r["tick"]) - int(r["birth_tick"]) >= threshold
                      for r in eligible)
        cohorts[str(age)] = [reached, len(eligible)]
    ranks = Counter()
    for row in latest.values():
        if "gathering_xp" in row:
            xp, level = int(row["gathering_xp"]), int(row["gathering_level"])
            require(0 <= xp <= 60000, "Invalid XP")
            require(level == sum(xp >= t for t in (2000, 10000, 25000, 40000, 60000)),
                    "Incorrect skill rank")
            ranks[str(level)] += 1
    return cohorts, dict(sorted(ranks.items()))


def audit_run(folder):
    config = json.loads((folder / "manifest.json").read_text())
    outcomes = [json.loads(line) for line in (folder / "outcomes.jsonl").read_text().splitlines()]
    expected = {(seed, site) for seed in range(config["first_seed"],
                config["first_seed"] + config["seeds"]) for site in config["sites"]}
    actual = {(o["seed"], o["site"]) for o in outcomes}
    require(actual == expected and len(outcomes) == len(expected), "Missing/duplicate outcomes")
    for o in outcomes:
        status = o["status"]
        require(status in ("complete", "capacity_stop"),
                f"Non-auditable outcome: {o}")
        require(o["exit_code"] == (0 if status == "complete" else 3), "Exit mismatch")
        stem = folder / f"seed-{o['seed']}-{o['site']}"
        row = final_row(stem.with_suffix(".csv"))
        end, births, deaths, living = (int(row[k]) for k in ("tick", "births", "deaths", "living"))
        require(row["status"] == status and int(row["requested_seed"]) == o["seed"],
                "Terminal status/seed mismatch")
        require(0 < end <= config["target_ticks"], "Invalid terminal tick")
        require(status != "complete" or end == config["target_ticks"], "Truncated completion")
        require(living + deaths == births + 2, "Population ledger mismatch")
        require(sum(int(row[k]) for k in CAUSES) == deaths, "Death causes mismatch")
        require(sum(int(row[k]) for k in ("infants", "children", "adolescents", "adults", "elders")) + 2 == living,
                "Life stage mismatch")
        if status == "capacity_stop":
            require(not int(row["active_remaining"]) or not int(row["history_remaining"]),
                    "Unexplained capacity stop")
        cohorts, ranks = audit_people(stem.with_suffix(".pixels.csv"), end, births,
                                      deaths, config["ticks_per_year"])
        print(json.dumps({"profile": config["profile"], "revision": config["source_revision"],
                          "seed": o["seed"], "site": o["site"], "status": status,
                          "years": round(end / config["ticks_per_year"], 4),
                          "living": living, "births": births, "deaths": deaths,
                          "causes": {k: int(row[k]) for k in CAUSES},
                          "cohort_reached_eligible": cohorts, "gathering_lifetime_ranks": ranks,
                          "active_remaining": int(row["active_remaining"]),
                          "history_remaining": int(row["history_remaining"]),
                          "discoveries": int(row["discoveries"])}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    try:
        folders = sorted(p.parent for p in args.root.glob("*/manifest.json"))
        require(folders, "No experiment manifests")
        for folder in folders:
            audit_run(folder)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        LOG.exception("Audit failed: %s", exc)
        return 1
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
