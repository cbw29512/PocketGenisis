"""Host-only long-horizon experiments; no official saves or automatic tuning."""
import argparse
import concurrent.futures
import datetime
import json
import logging
import os
from pathlib import Path
import uuid

from run import BINARIES, TICKS_PER_YEAR, run_seed

LOG = logging.getLogger("genesis-long-horizon")
PROFILES = {
    "annual-senescence-lean": ("/usr/local/bin/lab-world-lean", 4098, 8192),
    "annual-senescence-expanded": ("/usr/local/bin/lab-world-expanded", 8194, 16384),
}


def configuration(args, cpus, revision):
    """Validate limits before allocating an experiment directory or workers."""
    if not (1 <= args.years <= 10000 and 1 <= args.seeds <= 1000
            and 1 <= args.jobs <= min(20, len(cpus), args.seeds)
            and 0 <= args.first_seed <= 2**64 - args.seeds
            and 0 < args.cadence < 2**64):
        raise ValueError("Invalid horizon, seed range, cadence or CPU worker bound")
    if len(revision) != 40 or any(ch not in "0123456789abcdef" for ch in revision):
        raise ValueError("Image must record a full source revision")
    binary, active, history = PROFILES[args.profile]
    if not os.access(binary, os.X_OK):
        raise ValueError(f"Missing executable: {binary}")
    return {
        "schema": 2, "sites": ["natural"], "pixel_sample_ticks": 3600,
        "run_id": uuid.uuid4().hex, "source_revision": revision,
        "started_utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "profile": args.profile, "target_ticks": args.years * TICKS_PER_YEAR,
        "ticks_per_year": TICKS_PER_YEAR, "research_cadence": args.cadence,
        "first_seed": args.first_seed, "seeds": args.seeds, "jobs": args.jobs,
        "cpu_affinity": sorted(cpus), "active_capacity_including_founders": active,
        "history_capacity": history, "map_width": 100, "map_height": 60,
        "resume_supported": False, "capacity_stop_is_censored": True,
    }


def execute(folder, config):
    # Reuse the established evidence writer and outcome status vocabulary.
    BINARIES.update({key: value[0] for key, value in PROFILES.items()})
    counts = {"complete": 0, "capacity_stop": 0, "site_unavailable": 0, "failed": 0}
    with (folder / "outcomes.jsonl").open("x") as summary, \
            concurrent.futures.ThreadPoolExecutor(max_workers=config["jobs"]) as pool:
        futures = [pool.submit(run_seed, folder, config["profile"], seed,
                               config["target_ticks"], config["research_cadence"], "natural")
                   for seed in range(config["first_seed"],
                                     config["first_seed"] + config["seeds"])]
        for future in concurrent.futures.as_completed(futures):
            result = future.result()
            counts[result["status"]] += 1
            summary.write(json.dumps(result) + "\n")
            summary.flush()
            os.fsync(summary.fileno())
            LOG.info("%s", result)
    LOG.info("Finished: %s", counts)
    return 1 if counts["failed"] else 3 if counts["capacity_stop"] else 4 if counts["site_unavailable"] else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--profile", choices=PROFILES, default="annual-senescence-expanded")
    parser.add_argument("--years", type=int, default=1000)
    parser.add_argument("--seeds", type=int, default=6)
    parser.add_argument("--first-seed", type=int, default=43)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--cadence", type=int, default=60)
    parser.add_argument("--output", type=Path, default=Path("/results"))
    args = parser.parse_args()
    revision = Path("/opt/lab-source-revision").read_text().strip()
    config = configuration(args, os.sched_getaffinity(0), revision)
    folder = args.output / config["run_id"]
    folder.mkdir(parents=True, exist_ok=False)
    (folder / "manifest.json").write_text(json.dumps(config, indent=2) + "\n")
    LOG.info("Experiment %s: %s", folder, config)
    return execute(folder, config)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, ValueError):
        LOG.exception("Long-horizon experiment failed")
        raise SystemExit(1)
