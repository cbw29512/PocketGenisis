"""Compile existing experimental profiles with read-only species evidence."""
import argparse
import concurrent.futures
import csv
import logging
import json
import shlex
import subprocess
import time
from pathlib import Path

if __package__:
    from .report_demographics import report as demographic_report
else:
    from report_demographics import report as demographic_report

SOURCE = Path(__file__).resolve().parents[1]
MATCHED_PROFILES = {"senescence", "naturalbalance", "agefertility", "naturalbalancefertility"}
SPECIES = ("deer", "rabbit", "boar", "cattle", "chicken", "wolf", "bear")


def build(root, profile):
    # Matched comparison: reuse all existing senescence flags except mortality.
    source_profile = "senescence" if profile in ("naturalbalance", "agefertility", "naturalbalancefertility", "advancedgeology") else profile
    suffix = f"-o /usr/local/bin/lab-world-{source_profile}"
    line = next(line for line in (SOURCE / "lab/Dockerfile").read_text().splitlines()
                if line.endswith(suffix))
    command = shlex.split(line.removeprefix("RUN "))
    if profile in ("naturalbalance", "naturalbalancefertility"):
        old_flag = "-DPG_ANNUAL_SENESCENCE_PROBE"
        if command.count(old_flag) != 1:
            raise RuntimeError("Expected one senescence flag in matched control")
        command[command.index(old_flag)] = "-DPG_NATURAL_BALANCE_LAB_PROBE"
    if profile in ("agefertility", "naturalbalancefertility"):
        command.insert(1, "-DPG_AGE_FERTILITY_LAB_PROBE")
    if profile == "advancedgeology":
        command.insert(1, "-DPG_ADVANCED_GEOLOGY_LAB_PROBE")
    binary = root / f"lab-world-{profile}"
    command[-1] = str(binary)
    command.insert(1, "-DPG_WILDLIFE_CAUSE_EVIDENCE")
    subprocess.run(command, cwd=SOURCE, check=True)
    return binary


def simulate(root, binary, seed, years, arm, sample_years=0, revision=None):
    folder = root / f"seed-{seed}" / f"{binary.name}-{arm}"
    folder.mkdir(parents=True, exist_ok=False)
    ticks = years * 43200
    command = [str(binary), str(seed), str(ticks), "60",
               "natural", str(folder / "world")]
    if arm == "nature":
        command.append("nature-only")
        if sample_years:
            command.append(str(sample_years * 43200))
    logging.info("START seed=%s profile=%s arm=%s years=%s", seed, binary.name, arm, years)
    started = time.monotonic()
    with (folder / "world.csv").open("w") as out, (folder / "world.log").open("w") as err:
        result = subprocess.run(command, stdout=out, stderr=err, check=False)
    elapsed = time.monotonic() - started
    (folder / "exit-code.txt").write_text(f"{result.returncode}\n")
    (folder / "elapsed-seconds.txt").write_text(f"{elapsed:.3f}\n")
    if result.returncode:
        raise RuntimeError(f"Simulation exit={result.returncode}; inspect {folder / 'world.log'} and world.csv")
    last, peaks, first_zero = {}, {}, {}
    with (folder / "world.species.csv").open() as source:
        for row in csv.DictReader(source):
            name, living = row["species"], int(row["living"])
            last[name] = row
            peaks[name] = max(peaks.get(name, 0), living)
            if living == 0 and name not in first_zero:
                first_zero[name] = int(row["tick"])
    if set(last) != set(SPECIES) or any(int(r["tick"]) != ticks for r in last.values()):
        raise RuntimeError(f"Incomplete species evidence: {folder}")
    # Report accepted map separately: founding criteria may select an
    # alternative seed, so equal requested seeds need not be matched maps.
    with (folder / "world.csv").open() as source:
        final = None
        for row in csv.DictReader(source):
            final = row
    if not final or final["status"] != "complete" or int(final["tick"]) != ticks:
        raise RuntimeError(f"Incomplete world run: {folder}")
    lines = [f"seed={seed} accepted_seed={final['accepted_seed']} {binary.name} "
             f"{arm} years={years} elapsed_seconds={elapsed:.3f} fish={final['fish']} "
             f"food={final['food']} water={final['water']}"]
    if arm == "civilization":
        lines.append("Pixels " + " ".join(f"{key}={final[key]}" for key in
                     ("living", "births", "deaths", "under2_deaths", "starvation",
                      "dehydration", "old_age", "infants", "children", "adolescents")))
    with (folder / "world.ecology.csv").open() as source:
        ecology = None
        for row in csv.DictReader(source):
            ecology = row
    if not ecology or int(ecology["tick"]) != ticks:
        raise RuntimeError(f"Incomplete ecology sample: {folder}")
    lines.append("Fish " + " ".join(f"{key}={ecology[key]}" for key in
                 ("fish_births", "fish_deaths", "fish_water_deaths", "fish_food_deaths", "fish_caught")))
    if arm == "civilization":
        with (folder / "world.services.csv").open() as source:
            services = None
            for row in csv.DictReader(source):
                services = row
        if not services or int(services["tick"]) != ticks:
            raise RuntimeError(f"Incomplete services evidence: {folder}")
        keys = ("fields", "crop_harvests", "crop_food", "crop_distributed", "seed_delivered",
                "stored_food", "food_deposited", "food_withdrawn", "food_spoiled",
                "reserve_target", "reserve_refilling", "drying_pending", "dried_food", "drying_fuel", "drying_failed", "managed_animals", "livestock_meat",
                "mortal_farm_tasks", "observed_farm_lessons",
                "portable_gathered_food", "portable_consumed_food", "portable_spoiled_food",
                "portable_gathered_water", "portable_consumed_water")
        lines.append("Economy " + " ".join(f"{key}={services[key]}" for key in keys if key in services))
    if "wild_water_excursion" in ecology:
        lines.append(f"Neighbor water transferred={ecology['wild_water_excursion']}")
    if "hunt_attempts" in ecology:
        lines.append("Hunting " + " ".join(f"{k}={ecology[k]}" for k in
                     ("hunt_attempts", "hunt_successes", "hunt_energy", "hunt_unused")))
    for k in SPECIES:
        row = last[k]
        lines.append(k + " " + " ".join(f"{key}={row[key]}" for key in
                     ("initial", "living", "births", "predation", "hunted", "displaced",
                      "food_only", "water_only", "both", "unclassified", "captured")))
        if "juveniles" in row:
            lines[-1] += f" juveniles={row['juveniles']} adults={row['adults']}"
        zero = first_zero.get(k)
        lines[-1] += f" peak={peaks[k]} first_zero_year={zero / 43200:.2f}" if zero is not None else f" peak={peaks[k]} first_zero_year=none"
    profile = binary.name.removeprefix("lab-world-")
    if arm == "civilization" and profile in MATCHED_PROFILES and revision is not None:
        config = {"ticks_per_year": 43200, "source_revision": revision,
                  "profile": profile}
        report = demographic_report(folder / "world.csv", config)
        if report["individual_status"] != "aligned" or report["compiled_longevity_rules"] is None:
            raise RuntimeError(f"Incomplete matched demographic evidence: {folder}")
        with (folder / "demographics.json").open("x") as out:
            json.dump(report, out, indent=2)
            out.write("\n")
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("output", type=Path)
    parser.add_argument("--years", type=int, default=3)
    parser.add_argument("--seeds", nargs="+", type=int, default=[43, 46])
    parser.add_argument("--profiles", nargs="+", choices=("clock", "prey", "winter", "ration", "landwater", "waterbudget", "forage", "condition", "lush", "access", "escape", "dailyaccess", "age", "encounter", "farmers", "usefirst", "reservegoal", "priority", "apprentice", "batchstore", "drying", "storeuse", "farmrecovery", "senescence", "naturalbalance", "agefertility", "naturalbalancefertility", "advancedgeology"), default=["clock", "prey", "winter"])
    parser.add_argument("--arms", nargs="+", choices=("nature", "civilization"), default=["nature"])
    parser.add_argument("--workers", type=int, default=16)
    parser.add_argument("--sample-years", type=int, default=0,
                        help="Nature-only sample interval in years; zero preserves monthly evidence")
    args = parser.parse_args()
    nature_only = args.arms == ["nature"]
    if not 1 <= args.years <= (100000 if nature_only else 100) or not 1 <= args.workers <= 16:
        parser.error("nature years 1..100000; paired/civilization years 1..100; workers 1..16")
    if not 0 <= args.sample_years <= args.years or (args.sample_years and not nature_only):
        parser.error("sample-years must fit a nature-only run")
    if args.years > 100 and not args.sample_years:
        parser.error("long nature runs require an explicit sparse --sample-years interval")
    revision = None
    if set(args.profiles) & MATCHED_PROFILES and "civilization" in args.arms:
        # Capture provenance before compiling or starting the experiment.
        revision = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=SOURCE, text=True).strip()
        if subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=no"], cwd=SOURCE, text=True).strip():
            revision += "+dirty"
    root = args.output.resolve()
    root.mkdir(parents=True, exist_ok=True)
    with concurrent.futures.ThreadPoolExecutor(min(args.workers, len(args.profiles))) as pool:
        binaries = list(pool.map(lambda p: build(root, p), args.profiles))
    with concurrent.futures.ThreadPoolExecutor(args.workers) as pool:
        jobs = [pool.submit(simulate, root, b, s, args.years, a, args.sample_years, revision)
                for b in binaries for s in args.seeds for a in args.arms]
        for job in concurrent.futures.as_completed(jobs):
            print(job.result(), flush=True)


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        main()
    except Exception:
        logging.exception("Species audit failed")
        raise SystemExit(1)
