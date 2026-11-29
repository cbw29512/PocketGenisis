"""Read-only demographic audit. No engine feedback or outcome-dependent tuning."""
import argparse
import csv
import json
import logging
from pathlib import Path

YEAR = 43200
AGES = (1, 2, 5, 15, 18)
LOG = logging.getLogger("historical-audit")


def read_rows(path):
    with path.open(newline="") as stream:
        yield from csv.DictReader(stream)


def audit_world(path):
    """Use complete birth cohorts; exclude founders and separately track fatal deliveries."""
    end = None
    for end in read_rows(path):
        pass
    if end is None:
        raise ValueError(f"{path}: missing terminal metrics")
    horizon = int(end["tick"])
    lives = {}
    for row in read_rows(path.with_suffix(".pixels.csv")):
        ident = int(row["pixel_id"])
        event = row["event"]
        if ident < 3 or event == "sample":
            continue
        born, tick = int(row["birth_tick"]), int(row["tick"])
        if not 0 <= born <= tick <= horizon:
            raise ValueError(f"{path}: invalid event chronology for {ident}")
        rec = lives.setdefault(ident, {"birth": born, "live_birth": False, "death": None, "cause": 0})
        if rec["birth"] != born:
            raise ValueError(f"{path}: inconsistent birth tick")
        if event == "birth":
            if tick != born or rec["live_birth"] or rec["death"] is not None:
                raise ValueError(f"{path}: invalid duplicate birth")
            rec["live_birth"] = True
        elif event == "death":
            if rec["death"] is not None:
                raise ValueError(f"{path}: duplicate death")
            rec["death"], rec["cause"] = tick, int(row["death_cause"])
            if not 1 <= rec["cause"] <= 6:
                raise ValueError(f"{path}: invalid death cause")
        else:
            raise ValueError(f"{path}: unknown event {event}")
    dead = [p for p in lives.values() if p["death"] is not None]
    fatal = [p for p in lives.values() if not p["live_birth"]]
    if any(p["death"] != p["birth"] or p["cause"] != 4 for p in fatal):
        raise ValueError(f"{path}: missing live-birth evidence")
    if (len(lives) != int(end["births"]) or len(dead) != int(end["deaths"])
            or len(lives)-len(dead) != int(end["living"])-2
            or sum(p["death"]-p["birth"] < 2*YEAR for p in dead) != int(end["under2_deaths"])
            or sorted(lives) != list(range(3, 3+len(lives)))):
        raise ValueError(f"{path}: demographic reconciliation failed")
    causes = ("starvation", "dehydration", "old_age", "childbirth", "disease", "parental_childbirth")
    for cause, name in enumerate(causes, 1):
        if sum(p["cause"] == cause for p in dead) != int(end[name]):
            raise ValueError(f"{path}: {name} reconciliation failed")
    # Exclude fatal delivery identities from live-birth denominators because
    # the engine does not distinguish stillbirth from immediate neonatal death.
    # Also provide delivery-based counts; neither is silently labeled historical IMR.
    live = [p for p in lives.values() if p["live_birth"]]
    cohorts = {}
    for age in AGES:
        eligible = [p for p in live if p["birth"] + age*YEAR <= horizon]
        deaths = sum(p["death"] is not None and p["death"]-p["birth"] < age*YEAR for p in eligible)
        cohorts[str(age)] = {"eligible": len(eligible), "deaths": deaths,
                            "survival_pct": round(100*(len(eligible)-deaths)/len(eligible), 3) if eligible else None}
    # Person-years of observed mortal life; include right-censored living agents.
    exposure = sum((p["death"] if p["death"] is not None else horizon)-p["birth"] for p in live)/YEAR
    # Evidence of actual agricultural production, not a technology unlock.
    # Sampling bounds the first harvest to an interval; no invented exact date.
    previous = None
    first_harvest_interval = None
    for sample in read_rows(path.with_suffix(".services.csv")):
        tick, harvests = int(sample["tick"]), int(sample["crop_harvests"])
        if previous is not None and (tick <= previous[0] or harvests < previous[1]):
            raise ValueError(f"{path}: invalid agricultural service progression")
        if harvests and first_harvest_interval is None:
            first_harvest_interval = [previous[0] if previous else 0, tick]
        previous = (tick, harvests)
    if previous is None or previous[0] != horizon:
        raise ValueError(f"{path}: missing final agricultural evidence")
    return {"world": path.stem, "status": end["status"], "horizon_tick": horizon,
            "accepted_seed": int(end["accepted_seed"]), "deliveries": len(lives),
            "live_births_recorded": len(live), "fatal_deliveries_ambiguous": len(fatal),
            "living_mortals": int(end["living"])-2, "deaths": len(dead),
            "person_years": round(exposure, 4), "cohorts": cohorts,
            "first_harvest_sample_interval": first_harvest_interval,
            "crop_harvests": previous[1],
            "historical_stage": "unqualified",
            "causes": {name: int(end[name]) for name in causes}}


def main():
    logging.basicConfig(level=logging.INFO, format="%(levelname)s %(message)s")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("runs", nargs="+", type=Path)
    args = parser.parse_args()
    for folder in args.runs:
        manifest = json.loads((folder/"manifest.json").read_text())
        if manifest["ticks_per_year"] != YEAR:
            raise ValueError("unsupported calendar")
        results = []
        for path in sorted(folder.glob("seed-*.csv")):
            if path.name.count(".") == 1:
                results.append(audit_world(path))
        if not results:
            raise ValueError(f"{folder}: no world results")
        pooled = {}
        for age in AGES:
            n = sum(w["cohorts"][str(age)]["eligible"] for w in results)
            d = sum(w["cohorts"][str(age)]["deaths"] for w in results)
            pooled[str(age)] = {"eligible": n, "deaths": d,
                                "survival_pct": round(100*(n-d)/n, 3) if n else None}
        print(json.dumps({"run": folder.name, "profile": manifest["profile"],
                          "source_revision": manifest["source_revision"],
                          "pooled_cohorts_exploratory": pooled,
                          "worlds": results}, indent=2))
        LOG.info("Reconciled %s worlds; inspect manifest/outcomes for missing sites", len(results))


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Historical audit failed")
        raise SystemExit(1)
