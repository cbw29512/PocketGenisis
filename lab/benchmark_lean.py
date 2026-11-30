"""Isolated annual-senescence performance experiment; retain all evidence."""
import argparse
import csv
import io
import hashlib
import json
import logging
from pathlib import Path
import shlex
import subprocess
import time

LOG = logging.getLogger("genesis-benchmark")
TICKS_PER_YEAR = 43200


def profile_flags(source):
    """Extract exactly the already-reviewed lab profile, not a guessed list."""
    marker = "-o /usr/local/bin/lab-world-senescence"
    lines = [line for line in (source / "lab/Dockerfile").read_text().splitlines()
             if marker in line]
    if len(lines) != 1:
        raise ValueError("Expected exactly one annual-senescence compile command")
    tokens = shlex.split(lines[0])
    if tokens[:2] != ["RUN", "g++"] or tokens[-4:] != [
            "-Icore", "tools/lab_world.cpp", "-o",
            "/usr/local/bin/lab-world-senescence"]:
        raise ValueError("Unexpected compiler command")
    return tokens[2:-4]


def build(source, output, flags, extra):
    LOG.info("Compiling %s", output.name)
    subprocess.run(["g++", *flags, *extra, "-Icore", "tools/lab_world.cpp",
                    "-o", str(output)], cwd=source, check=True)


def hashes(folder, expanded=False):
    """Compare every emitted evidence CSV, including individual histories."""
    result = {}
    for path in sorted(folder.glob("*.csv")):
        digest = hashlib.sha256()
        if expanded and path.name == "world.csv":
            # Capacity is the only intentional output difference before the old
            # bound. Compare all other columns exactly, including each sample.
            with path.open(newline="") as stream:
                reader = csv.DictReader(stream)
                if not reader.fieldnames:
                    raise ValueError("Missing aggregate CSV header")
                buffer = io.StringIO()
                writer = csv.DictWriter(buffer, fieldnames=reader.fieldnames,
                                        lineterminator="\n")
                writer.writeheader()
                digest.update(buffer.getvalue().encode())
                for row in reader:
                    for field, delta in (("active_remaining", 4096),
                                         ("history_remaining", 8192)):
                        remaining = int(row[field]) - delta
                        if remaining <= 0:
                            raise ValueError("Expanded parity horizon must stay below old limits")
                        row[field] = str(remaining)
                    buffer.seek(0)
                    buffer.truncate(0)
                    writer.writerow(row)
                    digest.update(buffer.getvalue().encode())
            result[path.name] = digest.hexdigest()
            continue
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        result[path.name] = digest.hexdigest()
    if "world.csv" not in result or "world.pixels.csv" not in result:
        raise ValueError("Missing required evidence")
    return result


def run(binary, folder, seed, ticks, expanded=False):
    folder.mkdir()
    start = time.monotonic()
    with (folder / "world.csv").open("x") as out, (folder / "stderr.log").open("x") as err:
        process = subprocess.run([str(binary), str(seed), str(ticks), "60",
                                  "natural", str(folder / "world")],
                                 stdout=out, stderr=err, check=False)
    elapsed = time.monotonic() - start
    if process.returncode not in (0, 3):
        raise RuntimeError(f"{folder}: exit {process.returncode}; inspect stderr.log")
    return {"exit": process.returncode, "seconds": elapsed, "sha256": hashes(folder, expanded)}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--candidate", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--baseline-revision", required=True)
    parser.add_argument("--candidate-revision", required=True)
    parser.add_argument("--years", type=int, default=100)
    parser.add_argument("--seeds", type=int, nargs="+", default=[43])
    parser.add_argument("--native", action="store_true",
                        help="Also compare O3/native compiler candidate")
    parser.add_argument("--expanded", action="store_true",
                        help="Compare 8192-active profile before the old capacity limit")
    args = parser.parse_args()
    if not 1 <= args.years <= 10000 or not args.seeds or any(
            not 0 <= seed < 2**64 for seed in args.seeds):
        parser.error("Invalid horizon or seed")
    base, candidate = args.baseline.resolve(), args.candidate.resolve()
    for folder, revision in ((base, args.baseline_revision),
                             (candidate, args.candidate_revision)):
        # This benchmark requires detached pinned checkouts; no branch guesses.
        if len(revision) != 40 or any(ch not in "0123456789abcdef" for ch in revision):
            raise ValueError("Expected a full lowercase commit SHA")
        if (folder / ".git/HEAD").read_text().strip() != revision:
            raise ValueError(f"{folder}: checkout does not match supplied revision")
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=False)
    flags = profile_flags(base)
    if flags != profile_flags(candidate):
        raise ValueError("Profile compile flags differ; not a controlled comparison")
    configurations = [
        ("baseline", base, []),
        ("lean", candidate, ["-DPG_TRUSTED_POPULATION_LAB"]),
    ]
    if args.native:
        configurations.append(("native", candidate,
                               ["-DPG_TRUSTED_POPULATION_LAB", "-O3", "-march=native"]))
    if args.expanded:
        configurations.append(("expanded", candidate,
                               ["-DPG_TRUSTED_POPULATION_LAB", "-DPG_DISPOSABLE_8192_PROBE"]))
    manifest = {"years": args.years, "seeds": args.seeds, "cadence": 60,
                "baseline_revision": args.baseline_revision,
                "candidate_revision": args.candidate_revision,
                "flags": flags, "configurations": [(n, str(p), e) for n, p, e in configurations],
                "compiler": subprocess.check_output(["g++", "--version"], text=True)}
    (output / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    for name, source, extra in configurations:
        build(source, output / name, flags, extra)
    with (output / "comparisons.jsonl").open("x") as report:
        for seed in args.seeds:
            results = {}
            for name, _, _ in configurations:
                LOG.info("Running seed=%s variant=%s", seed, name)
                results[name] = run(output / name, output / f"{seed}-{name}",
                                    seed, args.years * TICKS_PER_YEAR,
                                    expanded=(name == "expanded"))
            reference = results["baseline"]
            for name, value in results.items():
                if name == "baseline":
                    continue
                parity = (reference["exit"] == value["exit"] and
                          reference["sha256"] == value["sha256"])
                summary = {"seed": seed, "variant": name, "evidence_parity": parity,
                           "headroom_normalized": name == "expanded",
                           "baseline_seconds": reference["seconds"],
                           "candidate_seconds": value["seconds"],
                           "speedup": reference["seconds"] / value["seconds"],
                           "exit": value["exit"]}
                report.write(json.dumps(summary) + "\n")
                report.flush()
                LOG.info("%s", summary)
                if not parity:
                    raise RuntimeError("Evidence differs; do not adopt optimization")
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(levelname)s %(message)s")
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError):
        LOG.exception("Benchmark failed; retained outputs for inspection")
        raise SystemExit(1)
