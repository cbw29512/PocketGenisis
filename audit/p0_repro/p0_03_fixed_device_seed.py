#!/usr/bin/env python3
"""P0-3 (audit D3): every Elecrow device founds the same world.

benchmarks/elecrow/src/integrated_sd.cpp:178  -> sim->create(42)
benchmarks/elecrow/src/genesis_trial.cpp:61   -> observer::trial::create(43)
esp_fill_random() (integrated_sd.cpp:175) is used only for the world UUID.

This is a static regression check (firmware cannot execute on the host).
EXPECTED after fix: no literal seed passed to create() on any device path;
the founding seed is derived from hardware entropy (esp_fill_random /
esp_random), persisted in the identity manifest + checkpoint, and an explicit
seed is only accepted via a test/maintenance command.
Exit 0 = fixed, 1 = defect reproduced, 2 = setup error.
Usage: p0_03_fixed_device_seed.py /path/to/PocketGenisis
"""
import pathlib, re, sys
repo = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "../../PocketGenisis")
src = repo / "benchmarks/elecrow/src"
if not src.is_dir():
    print("SETUP ERROR: no", src); sys.exit(2)
literal = re.compile(r"\bcreate\s*\(\s*(\d+)\s*\)")
hits = []
for f in sorted(src.glob("*.cpp")):
    for n, line in enumerate(f.read_text().splitlines(), 1):
        m = literal.search(line)
        if m:
            hits.append(f"{f.relative_to(repo)}:{n}: seed {m.group(1)}: {line.strip()}")
seed_from_entropy = False
for f in sorted(src.glob("*.cpp")):
    t = f.read_text()
    # A fix should visibly derive the founding seed from the entropy buffer.
    if re.search(r"(seed\w*\s*=.*entropy|seed_from_entropy|founding_seed\s*=)", t):
        seed_from_entropy = True
print("EXPECTED: no literal founding seed on device paths; seed derived from hardware entropy and persisted")
print("ACTUAL:  ", "; ".join(hits) if hits else "no literal seeds",
      "| entropy-derived seed found:" , seed_from_entropy)
if hits or not seed_from_entropy:
    print("RESULT:   FAIL (defect reproduced)"); sys.exit(1)
print("RESULT:   PASS"); sys.exit(0)
