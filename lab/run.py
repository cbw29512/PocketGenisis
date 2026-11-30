"""Run isolated, deterministic experiments; never open an Elecrow save."""
import argparse
import concurrent.futures
import datetime
import json
import logging
import os
from pathlib import Path
import subprocess
import time
import uuid

LOG = logging.getLogger("genesis-lab")
TICKS_PER_YEAR = 43_200
BINARIES = {"baseline": "/usr/local/bin/lab-world",
            "infant-care": "/usr/local/bin/lab-world-care",
            "shelter-wear": "/usr/local/bin/lab-world-shelter",
            "mortal-aptitude": "/usr/local/bin/lab-world-aptitude",
            "mortal-farming": "/usr/local/bin/lab-world-mortal-farming",
            "exceptional-falls": "/usr/local/bin/lab-world-falls",
            "scarcity-exploration": "/usr/local/bin/lab-world-scarcity",
            "care-triage": "/usr/local/bin/lab-world-triage",
            "age-nutrition": "/usr/local/bin/lab-world-age-nutrition",
            "resource-memory": "/usr/local/bin/lab-world-resource-memory",
            "portable-supplies": "/usr/local/bin/lab-world-portable",
            "calibrated-civilization": "/usr/local/bin/lab-world-calibrated",
            "proactive-survival": "/usr/local/bin/lab-world-proactive",
            "settled-founders": "/usr/local/bin/lab-world-settled",
            "daily-subsistence": "/usr/local/bin/lab-world-daily",
            "family-provisioning": "/usr/local/bin/lab-world-family",
            "inherited-endurance": "/usr/local/bin/lab-world-endurance",
            "inherited-perception": "/usr/local/bin/lab-world-perception",
            "deprivation-clock": "/usr/local/bin/lab-world-deprivation",
            "inherited-constitution": "/usr/local/bin/lab-world-constitution",
            "family-carrying": "/usr/local/bin/lab-world-family-carry",
            "inherited-strength": "/usr/local/bin/lab-world-strength",
            "inherited-intelligence": "/usr/local/bin/lab-world-intelligence",
            "combined-capabilities": "/usr/local/bin/lab-world-combined",
            "rpg-rolls": "/usr/local/bin/lab-world-rpg-rolls",
            "rpg-development": "/usr/local/bin/lab-world-rpg-development",
            "rpg-parental-development": "/usr/local/bin/lab-world-parental",
            "rpg-aging": "/usr/local/bin/lab-world-aging",
            "rpg-skills": "/usr/local/bin/lab-world-skills",
            "wildlife-breeding": "/usr/local/bin/lab-world-breeding",
            "habitat-ecology": "/usr/local/bin/lab-world-habitat",
            "ecological-equilibrium": "/usr/local/bin/lab-world-equilibrium",
            "wildlife-budget": "/usr/local/bin/lab-world-budget",
            "aquatic-habitat": "/usr/local/bin/lab-world-aquatic",
            "wildlife-movement": "/usr/local/bin/lab-world-movement",
            "wildlife-clock": "/usr/local/bin/lab-world-clock",
            "wildlife-prey": "/usr/local/bin/lab-world-prey",
            "winter-forage": "/usr/local/bin/lab-world-winter",
            "wildlife-ration": "/usr/local/bin/lab-world-ration",
            "diffuse-land-water": "/usr/local/bin/lab-world-landwater",
            "finite-water-budget": "/usr/local/bin/lab-world-waterbudget",
            "rooted-forage": "/usr/local/bin/lab-world-forage",
            "cohort-condition": "/usr/local/bin/lab-world-condition",
            "lush-founding": "/usr/local/bin/lab-world-lush",
            "local-water-access": "/usr/local/bin/lab-world-access",
            "wildlife-resource-search": "/usr/local/bin/lab-world-escape",
            "daily-resource-access": "/usr/local/bin/lab-world-dailyaccess",
            "wildlife-age": "/usr/local/bin/lab-world-age",
            "wildlife-encounters": "/usr/local/bin/lab-world-encounter",
            "integrated-mortal-farming": "/usr/local/bin/lab-world-farmers",
            "portable-use-first": "/usr/local/bin/lab-world-usefirst",
            "local-reserve-goal": "/usr/local/bin/lab-world-reservegoal",
            "survival-priority": "/usr/local/bin/lab-world-priority",
            "farm-apprenticeship": "/usr/local/bin/lab-world-apprentice",
            "age-aware-storage": "/usr/local/bin/lab-world-batchstore",
            "heat-drying": "/usr/local/bin/lab-world-drying",
            "communal-store-use": "/usr/local/bin/lab-world-storeuse",
            "farm-recovery": "/usr/local/bin/lab-world-farmrecovery",
            "annual-senescence": "/usr/local/bin/lab-world-senescence"}


def run_seed(directory, profile, seed, ticks, cadence, site):
    """Exclusive per-seed output; preserve errors and capacity stops."""
    stem = directory / f"seed-{seed}-{site}"
    start = time.monotonic()
    try:
        with stem.with_suffix(".csv").open("x") as output, \
                stem.with_suffix(".log").open("x") as errors:
            result = subprocess.run(
                [BINARIES[profile], str(seed), str(ticks), str(cadence),
                 site, str(stem)],
                stdout=output, stderr=errors, check=False,
            )
        code = result.returncode
        status = {0: "complete", 3: "capacity_stop", 4: "site_unavailable"}.get(code, "failed")
        return {"seed": seed, "site": site, "status": status, "exit_code": code,
                "elapsed_seconds": round(time.monotonic() - start, 3)}
    except (OSError, ValueError):
        LOG.exception("Seed %s failed", seed)
        return {"seed": seed, "site": site, "status": "failed", "exit_code": 1,
                "elapsed_seconds": round(time.monotonic() - start, 3)}


def main():
    logging.basicConfig(level=logging.INFO,
                        format="%(asctime)s %(levelname)s %(message)s")
    parser = argparse.ArgumentParser()
    parser.add_argument("--profile", choices=BINARIES, default="baseline")
    parser.add_argument("--years", type=int, default=100)
    parser.add_argument("--seeds", type=int, default=32)
    parser.add_argument("--first-seed", type=int, default=0)
    parser.add_argument("--jobs", type=int, default=4)
    # Cadence 60 matches the current persistent observer's test policy.
    # 43200 is the existing normal research cadence; neither changes clock speed.
    parser.add_argument("--cadence", type=int, default=60)
    parser.add_argument("--smoke", action="store_true")
    parser.add_argument("--sites", nargs="+", choices=["natural", "lowland", "grassland", "forest"], default=["natural"])
    parser.add_argument("--output", type=Path, default=Path("/results"))
    args = parser.parse_args()
    if not (1 <= args.years <= 10000 and 1 <= args.seeds <= 1000
            and 1 <= args.jobs <= 4 and args.cadence > 0
            and 0 <= args.first_seed <= 2**64 - args.seeds
            and args.cadence < 2**64):
        parser.error("invalid years, seeds, first-seed, jobs or cadence")
    ticks = 120 if args.smoke else args.years * TICKS_PER_YEAR
    revision = Path("/opt/lab-source-revision").read_text().strip()
    if not revision or revision == "unknown":
        raise RuntimeError("build must record source revision")
    run_id = uuid.uuid4().hex
    folder = args.output / run_id
    folder.mkdir(parents=True, exist_ok=False)
    manifest = {
        "schema": 2, "sites": list(dict.fromkeys(args.sites)),
        "pixel_sample_ticks": 3600, "run_id": run_id, "source_revision": revision,
        "started_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "profile": args.profile, "target_ticks": ticks,
        "ticks_per_year": TICKS_PER_YEAR, "research_cadence": args.cadence,
        "first_seed": args.first_seed, "seeds": args.seeds, "jobs": args.jobs,
        "active_capacity_including_founders": 4098, "history_capacity": 8192,
        "map_width": 100, "map_height": 60,
        "resume_supported": False,
    }
    (folder / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    LOG.info("Experiment %s: %s seeds, %s ticks each", folder, args.seeds, ticks)
    failures = 0
    capacity = 0
    unavailable = 0
    with (folder / "outcomes.jsonl").open("x") as summary, \
            concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        futures = [pool.submit(run_seed, folder, args.profile, seed, ticks, args.cadence, site)
                   for seed in range(args.first_seed, args.first_seed + args.seeds)
                   for site in manifest["sites"]]
        for future in concurrent.futures.as_completed(futures):
            result = future.result()
            summary.write(json.dumps(result) + "\n")
            summary.flush()
            os.fsync(summary.fileno())
            LOG.info("%s", result)
            failures += result["status"] == "failed"
            capacity += result["status"] == "capacity_stop"
            unavailable += result["status"] == "site_unavailable"
    LOG.info("Finished: failed=%s capacity_stops=%s unavailable=%s", failures, capacity, unavailable)
    return 1 if failures else 3 if capacity else 4 if unavailable else 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, ValueError):
        LOG.exception("Experiment runner failed")
        raise SystemExit(1)
