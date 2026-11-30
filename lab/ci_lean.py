"""CI: compile and execute the actual full lab profile, not a reduced fixture."""
import logging
from pathlib import Path
import subprocess
import tempfile

from benchmark_lean import build, profile_flags, run, TICKS_PER_YEAR

LOG = logging.getLogger("lean-profile-ci")


def main():
    source = Path(__file__).resolve().parents[1]
    flags = profile_flags(source)
    variants = {
        "strict": [],
        "lean": ["-DPG_TRUSTED_POPULATION_LAB"],
        "expanded": ["-DPG_TRUSTED_POPULATION_LAB", "-DPG_DISPOSABLE_8192_PROBE"],
    }
    with tempfile.TemporaryDirectory(prefix="genesis-lean-ci-") as scratch:
        root = Path(scratch)
        for name, extra in variants.items():
            build(source, root / name, flags, extra)
        # Real births and multiple sample boundaries; no synthetic forced outcomes.
        for seed in (43, 46):
            results = {name: run(root / name, root / f"{seed}-{name}", seed,
                                 10 * TICKS_PER_YEAR, expanded=name == "expanded")
                       for name in variants}
            base = results["strict"]
            for name, result in results.items():
                if result["exit"] != 0 or result["sha256"] != base["sha256"]:
                    raise RuntimeError(f"Seed {seed}: {name} evidence parity failed")
                LOG.info("seed=%s variant=%s evidence parity passed", seed, name)
    return 0


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        raise SystemExit(main())
    except (OSError, ValueError, RuntimeError, subprocess.SubprocessError):
        LOG.exception("Full-profile optimization qualification failed")
        raise SystemExit(1)
