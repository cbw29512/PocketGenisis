"""Read-only demographics for active or finished laboratory experiments.

CSV evidence only: no simulation, save, random state or resource changes.
A cohort is eligible only once its birth is at least the target age in the past.
Immortal founders are excluded from all mortality and survival statistics.
"""
import argparse
import csv
import json
import logging
from pathlib import Path

if __package__:
    from .demographic_cohorts import cohort_evidence
    from .age_exposure import summarize_age_exposure
    from .longevity_statistics import summarize as longevity_summary
    from .instability_statistics import summarize as instability_summary
else:
    from demographic_cohorts import cohort_evidence
    from age_exposure import summarize_age_exposure
    from longevity_statistics import summarize as longevity_summary
    from instability_statistics import summarize as instability_summary

LOG = logging.getLogger(__name__)
AGES = (1, 2, 5, 15, 18, 45, 70)


def complete_rows(path):
    # A concurrent writer may leave the final line incomplete. The lab emits
    # unquoted single-line records; never interpret a partial record.
    with path.open(newline="") as stream:
        header = stream.readline()
        if not header.endswith("\n"):
            raise ValueError(f"Missing complete header: {path}")
        rows = csv.DictReader((line for line in stream if line.endswith("\n")),
                              fieldnames=next(csv.reader([header])))
        for row in rows:
            if None in row or any(value is None for value in row.values()):
                raise ValueError(f"Malformed CSV row: {path}")
            yield row


def survival(people, end, year):
    """Return exact matured birth-cohort survival, not deaths / all births."""
    result = {}
    for age in AGES:
        eligible = [p for p in people if end - p["birth"] >= age * year]
        reached = sum(p["last"] - p["birth"] >= age * year for p in eligible)
        result[str(age)] = {
            "eligible_births": len(eligible), "reached_age": reached,
            "survival_percent": round(100 * reached / len(eligible), 2)
            if eligible else None,
        }
    return result


def population_history(path, year):
    previous = latest = None
    peak = 0
    for row in complete_rows(path):
        tick, births, deaths, living = (int(row[k]) for k in
                                        ("tick", "births", "deaths", "living"))
        if min(tick, births, deaths, living) < 0 or living + deaths != births + 2:
            raise ValueError("Invalid population ledger")
        if latest and any(int(row[k]) < int(latest[k])
                          for k in ("tick", "births", "deaths")):
            raise ValueError("Non-monotonic cumulative counters")
        previous, latest = latest, row
        peak = max(peak, living)
    if latest is None:
        raise ValueError("No complete population snapshot")
    end = int(latest["tick"])
    interval = None
    if previous is not None and end > int(previous["tick"]):
        interval = {"years": (end - int(previous["tick"])) / year,
                    **{k: int(latest[k]) - int(previous[k])
                       for k in ("births", "deaths", "living")}}
    return latest, peak, interval


def individual_history(path, end, births, deaths):
    people = {}
    for row in complete_rows(path):
        ident, tick, birth = (int(row[k]) for k in ("pixel_id", "tick", "birth_tick"))
        if tick > end:
            break
        if ident <= 2:
            continue
        event = row["event"]
        if not 0 <= birth <= tick or event not in ("birth", "death", "sample"):
            raise ValueError("Invalid individual event")
        previous = people.get(ident)
        if previous and (previous["birth"] != birth or previous["last"] > tick
                         or previous["dead"]):
            raise ValueError(f"Invalid lifetime ordering: {ident}")
        people[ident] = {"birth": birth, "last": tick, "dead": event == "death",
                         "cause": row.get("death_cause") or "unavailable", "id": ident,
                         "live_birth": event == "birth" or bool(previous and previous["live_birth"]),
                         "parents": (row.get("parent1"), row.get("parent2"))}
    dead = [p for p in people.values() if p["dead"]]
    live = [p for p in people.values() if not p["dead"]]
    # Require both files to agree at the same observation tick. If the
    # writer has not flushed its individual snapshots yet, defer the report.
    if (set(people) != set(range(3, births + 3)) or len(dead) != deaths
            or any(p["last"] != end for p in live)):
        return None
    return list(people.values())


def report(path, config):
    year = int(config["ticks_per_year"])
    if year <= 0:
        raise ValueError("Invalid tick/year conversion")
    row, peak, interval = population_history(path, year)
    end, births, deaths = (int(row[k]) for k in ("tick", "births", "deaths"))
    result = {"revision": config["source_revision"], "profile": config["profile"],
              "seed": int(row["requested_seed"]), "file": path.name,
              "status": row["status"], "year": end / year,
              "living": int(row["living"]), "births": births, "deaths": deaths,
              "sampled_peak": peak, "last_interval": interval,
              "world_food": int(row["food"]), "world_water": int(row["water"]),
              "under2_deaths": int(row["under2_deaths"]) if "under2_deaths" in row else None,
              "cohort_survival": None, "live_birth_evidence": None, "mean_observed_death_age": None,
              "oldest_living_mortal_age": None, "individual_status": "unavailable",
              "longevity_statistics": None, "age_mortality_exposure": None,
              "instability_statistics": instability_summary(complete_rows(path), end, year)}
    # The opt-in demographic profile exports the live nutritional
    # distribution. Older runs correctly report this as unavailable.
    nutrition_columns = ("nutrition_count", "nutrition_mean", "nutrition_p10",
                         "nutrition_median", "nutrition_p90", "nutrition_under70",
                         "nutrition_under40", "nutrition_under20")
    result["nutrition"] = (
        {key: int(row[key]) for key in nutrition_columns}
        if all(key in row and row[key] != "" for key in nutrition_columns)
        else None
    )
    # Older runs lack this sidecar. Unknown is not a zero technology benefit.
    rules = path.with_suffix(".longevity-rules.json")
    result["compiled_longevity_rules"] = None
    if rules.exists():
        data = json.loads(rules.read_text())
        if (data.get("schema") != 1 or data.get("scope") != "compiled_lab_rules"
                or data.get("ticks_per_year") != year):
            raise ValueError(f"Invalid longevity rules evidence: {rules}")
        result["compiled_longevity_rules"] = data
    ledger = path.with_suffix(".pixels.csv")
    if not ledger.exists():
        return result
    people = individual_history(ledger, end, births, deaths)
    if people is None:
        result["individual_status"] = "not_aligned_at_snapshot"
        return result
    # Keep ambiguous fatal deliveries separate from live-born mortality.
    # Validate the evidence before filtering so missing births cannot vanish.
    age_exposure = summarize_age_exposure(people, end, year)
    live_births = [p for p in people if p["live_birth"]]
    dead = [(p["last"] - p["birth"]) / year for p in live_births if p["dead"]]
    live = [(p["last"] - p["birth"]) / year for p in live_births if not p["dead"]]
    result.update(individual_status="aligned", cohort_survival=survival(live_births, end, year),
                  age_mortality_exposure=age_exposure,
                  longevity_statistics=longevity_summary(people, end, year),
                  live_birth_evidence=cohort_evidence(people, end, year),
                  mean_observed_death_age=round(sum(dead) / len(dead), 4) if dead else None,
                  oldest_living_mortal_age=round(max(live), 4) if live else None,
                  deaths_by_age={"under1": sum(a < 1 for a in dead),
                                 "1_to_4": sum(1 <= a < 5 for a in dead),
                                 "5_to_14": sum(5 <= a < 15 for a in dead),
                                 "15_to_64": sum(15 <= a < 65 for a in dead),
                                 "65_plus": sum(a >= 65 for a in dead)})
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    args = parser.parse_args()
    try:
        manifests = sorted(args.root.glob("*/manifest.json"))
        if not manifests:
            raise ValueError("No experiment manifests")
        for manifest in manifests:
            config = json.loads(manifest.read_text())
            for path in sorted(manifest.parent.glob("seed-*.csv")):
                if path.name.count(".") != 1:
                    continue
                try:
                    print(json.dumps(report(path, config)), flush=True)
                except (OSError, ValueError, KeyError, TypeError) as exc:
                    LOG.exception("Cannot read %s: %s", path, exc)
                    return 1
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Demographic report failed")
        return 1
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
