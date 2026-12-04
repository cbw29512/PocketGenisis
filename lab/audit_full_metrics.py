"""Audit every committed 100-year baseline segment without modifying evidence."""
import argparse
import logging
import tempfile
from collections import Counter, defaultdict
from full_metric_audit_checks import check_snapshots, check_rolls
from full_metric_audit_base import *
from audit_millennium import audit_people
from full_metric_audit_world import catalog, check_annual_event, check_land, individual_metrics

LOG = logging.getLogger("full-metric-audit")


def inventory(path, metrics):
    for row in rows(path):
        for key, value in row.items():
            m = metrics.setdefault(key, {"observations": 0, "blank": 0, "numeric": 0,
                                         "min": None, "max": None})
            m["observations"] += 1
            if not value:
                m["blank"] += 1
                continue
            try:
                n = int(value)
            except ValueError:
                continue
            m["numeric"] += 1
            m["min"] = n if m["min"] is None else min(n, m["min"])
            m["max"] = n if m["max"] is None else max(n, m["max"])


def audit_seed(root, seed, years):
    folder = root / f"seed-{seed}"
    config = meta(folder / "run.meta")
    end = years * YEAR
    final = meta(folder / f"final-{end}.meta")
    require(final["status"] == "complete", "run did not complete")
    equal(int(final["tick"]), end, "final tick")
    equal(int(config["cadence"]), YEAR, "research cadence")
    equal(int(config["ticks_per_year"]), YEAR, "calendar")
    equal(int(config["requested_seed"]), seed, "requested seed")
    for key in ("requested_seed", "accepted_seed", "cadence", "source_revision",
                "profile_identity", "rules_id", "mechanic_bits"):
        equal(final[key], config[key], "final provenance " + key)
    segments = sorted(((meta(p / "segment.meta"), p) for p in (folder / "segments").glob("*.segment")),
                      key=lambda entry: int(entry[0]["start_tick"]))
    equal(len(segments), years, "yearly segment count")
    errors, metrics, counters = [], {}, Counter()
    roll_stats = defaultdict(Rolls)
    annual = []
    previous = 0
    person_header = None
    def attempt(label, action):
        try:
            return action()
        except (OSError, ValueError, KeyError, TypeError, AssertionError) as exc:
            LOG.error("%s: %s", label, exc)
            errors.append({"check": label, "error": str(exc)})
            return None
    entries = attempt("catalog and shadow policy", lambda: catalog(folder))
    with tempfile.TemporaryDirectory() as scratch:
        people = Path(scratch) / "pixels.csv"
        with people.open("w", newline="", encoding="utf-8") as merged:
            writer = None
            for m, segment in segments:
                start, stop = int(m["start_tick"]), int(m["end_tick"])
                equal(start, previous, "continuous evidence prefix")
                equal(stop - start, YEAR, "annual segment length")
                previous = stop
                for key in ("requested_seed", "accepted_seed", "cadence", "source_revision",
                            "profile_identity", "rules_id", "mechanic_bits"):
                    equal(m[key], config[key], "segment provenance " + key)
                label = f"seed={seed} year={stop // YEAR}"
                files = attempt(label + " manifest", lambda: verify_manifest(segment, m))
                prefix = segment / f"seed-{seed}"
                data = attempt(label + " annual CSV/JSON", lambda: year_rows(prefix))
                if data:
                    equal(int(data[0]["tick"]), start, "start snapshot")
                    equal(int(data[-1]["tick"]), stop, "end snapshot")
                    annual.append(data[-1])
                    attempt(label + " terrain", lambda: check_land(prefix, data[0], config))
                    if entries:
                        category = attempt(label + " annual event", lambda: check_annual_event(prefix, data[0], data[-1], entries))
                        if category:
                            counters["world_category:" + category] += 1
                    attempt(label + " start cross-checks", lambda: check_snapshots(prefix, data[0]))
                    attempt(label + " end cross-checks", lambda: check_snapshots(prefix, data[-1]))
                attempt(label + " probability and events", lambda: check_rolls(prefix, roll_stats, counters))
                # Inventory all CSV columns even when another check fails.
                for path in sorted(segment.glob("*.csv")):
                    suffix = path.name.removeprefix(f"seed-{seed}.")
                    attempt(label + " inventory " + suffix,
                            lambda: inventory(path, metrics.setdefault(suffix, {})))
                for row in rows(Path(str(prefix) + ".pixels.csv")):
                    if writer is None:
                        writer = csv.DictWriter(merged, fieldnames=list(row))
                        writer.writeheader()
                    writer.writerow(row)
        equal(previous, end, "complete calendar")
        if annual and int(annual[-1]["tick"]) == end:
            last = annual[-1]
            lifespan = attempt("lifetime identities and cohort survival",
                               lambda: audit_people(people, end, int(last["births"]),
                                                    int(last["deaths"]), YEAR))
            individual = attempt("individual Pixel metrics", lambda: individual_metrics(people, end))
        else:
            last, lifespan, individual = {}, None, None
    result = {"seed": seed, "source_revision": config["source_revision"],
              "accepted_seed": config["accepted_seed"], "years": years,
              "segments": len(segments), "errors": errors,
              "final": last, "cohort_survival_and_skill_ranks": lifespan,
              "individual_metrics": individual,
              "rolls": {k: v.report() for k, v in sorted(roll_stats.items())},
              "event_counts": dict(counters),
              "expected_active_world_categories": dict(Counter(r["effective_category"] for r in entries)) if entries else None, "annual": annual,
              "column_inventory": metrics,
              "limitations": ["Inventory is not semantic certification of every field.",
                              "Unrecorded eligibility checks and unsupported mechanics are not measured.",
                              "Observed roll residuals are descriptive, not independent-trial hypothesis tests.",
                              "Only annual boundary cross-checks; other snapshot fields are inventoried.",
                              "This baseline uses the legacy active world-event policy."]}
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--years", type=int, default=100)
    parser.add_argument("--seeds", type=int, nargs="+", default=[1, 2, 3])
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    report = []
    for seed in args.seeds:
        try:
            result = audit_seed(args.root, seed, args.years)
            report.append(result)
            LOG.info("Seed %s: %s audit errors, %s segments", seed, len(result["errors"]), result["segments"])
        except (OSError, ValueError, KeyError, TypeError, AssertionError) as exc:
            LOG.exception("Seed %s audit could not complete", seed)
            report.append({"seed": seed, "errors": [{"check": "audit", "error": str(exc)}]})
    try:
        # The report is a new artifact, never an overwrite of evidence.
        with args.output.open("x", encoding="utf-8") as stream:
            json.dump(report, stream, indent=2)
            stream.write("\n")
    except OSError:
        LOG.exception("Could not create report")
        return 1
    return int(any(r["errors"] for r in report))


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
