#!/usr/bin/env bash
set -euo pipefail
binary=${1:?supply the compiled lab-full-engine binary}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
mkdir -p "$scratch/resumed" "$scratch/direct"
# The control stays uninstrumented even when the caller exports profiling.
unset PG_PROFILE_PHASES PG_PROFILE_SEGMENTS

# Stop cleanly at one year, then continue the same experiment to year two.
"$binary" --seed 47 --years 1 --cadence 43200 --output "$scratch/resumed" 2>"$scratch/control.log"
"$binary" --resume --seed 47 --years 2 --cadence 43200 --output "$scratch/resumed" 2>>"$scratch/control.log"
# Neither diagnostic should appear in the disabled control.
if grep -E '^LAB_(ENGINE_PHASES|SEGMENT_TIMING) ' "$scratch/control.log"; then
    echo "unexpected profiling in uninstrumented control" >&2
    exit 1
fi
PG_PROFILE_PHASES=1 PG_PROFILE_SEGMENTS=1 "$binary" --seed 47 --years 2 --cadence 43200 --output "$scratch/direct" 2>"$scratch/profile.log"
check_profile() {
python3 - "$@" <<'PY'
import pathlib
import sys

phases = {"prelude_ns", "survival_ns", "disease_ns", "mortality_ns",
          "lifecycle_ns", "renewal_ns", "research_construction_ns",
          "economy_ns", "animal_ecology_ns", "finalization_ns"}

def records(prefix):
    return [dict(part.split("=", 1) for part in line.split()[1:])
            for line in pathlib.Path(sys.argv[1]).read_text().splitlines()
            if line.startswith(prefix + " ")]

fine, coarse = records("LAB_ENGINE_PHASES"), records("LAB_SEGMENT_TIMING")
start, *ends = map(int, sys.argv[2:])
assert len(fine) == len(coarse) == len(ends)
for row, total, tick in zip(fine, coarse, ends):
    assert set(row) == phases | {"seed", "end_tick", "ticks"}
    assert row["seed"] == total["seed"] == "47"
    assert int(row["end_tick"]) == int(total["end_tick"]) == tick
    assert int(row["ticks"]) == int(total["ticks"]) == tick - start
    start = tick
    elapsed = [int(row[name]) for name in phases]
    assert min(elapsed) >= 0 and 0 < sum(elapsed) <= int(total["engine_ns"])
PY
}
check_profile "$scratch/profile.log" 0 43200 86400

resumed="$scratch/resumed/seed-47"
direct="$scratch/direct/seed-47"
cmp "$resumed/checkpoint/full-world.pglf" "$direct/checkpoint/full-world.pglf"
cmp "$resumed/checkpoint/full-world.previous.pglf" "$direct/checkpoint/full-world.previous.pglf"
# Read the actual published checkpoint, not a tick supplied by the test.
# Compare live and explicitly pinned reads, and ensure observation is read-only.
PYTHONPATH="$(dirname "$0"):/src/lab" python3 - "$resumed" <<'PY'
import pathlib
import sys
from observatory_live_checkpoint import live_pixel
from observatory_pixel_segments import query
from observatory_live_checkpoint import committed_checkpoint
from observatory_live_world import live_world
from observatory_live_map import live_map
from observatory_live_publication import build_live_snapshot
from observatory_live_html import render
from audit_personality_prefix import meta

root = pathlib.Path(sys.argv[1])
path = root / "checkpoint" / "full-world.pglf"
before = path.read_bytes()
observed = live_pixel(root, 1)
assert observed["checkpoint_tick"] == 86400
observed.pop("checkpoint_envelope")
assert observed == query(root, 86400, 1)
checkpoint = committed_checkpoint(root, final_digest=True)
final = meta(root / "final-86400.meta")
assert checkpoint["digest"] == final["digest"]
assert checkpoint["resident_deaths"] == final["resident_deaths"]
assert live_world(root)["checkpoint"]["tick"] == 86400
current = live_map(root)
assert current["checkpoint"]["tick"] == 86400
assert len(current["pixels"]) == checkpoint["living_mortals"] + 2
if meta(root / "run.meta").get("observer_map_evidence_version") == "1":
    assert len(current["terrain"]) == checkpoint["map_width"] * checkpoint["map_height"]
    assert all("rgb565" in pixel and "condition_flags" in pixel for pixel in current["pixels"])
    snapshot = build_live_snapshot(root, "11111111-1111-4111-8111-111111111111")
    assert snapshot["manifest"]["tick"] == 86400
    assert len(snapshot["map"]["pixels"]) == checkpoint["living_mortals"] + 2
    page = render(snapshot)
    assert 'viewBox="0 0 800 480"' in page
    assert "experimental observer" in page
    assert str(root) not in page
assert path.read_bytes() == before
PY
for file in run.meta event_catalog.csv accounting_gaps.csv final-86400.meta; do
    cmp "$resumed/$file" "$direct/$file"
done

# Both paths must produce the same two yearly evidence segments. Ignore only
# invocation-specific status/timing fields in the annual runner summaries.
python3 - "$resumed" "$direct" <<'PY'
import csv
import json
import pathlib
import sys

resumed, direct = map(pathlib.Path, sys.argv[1:])
volatile = {"status", "elapsed_ms", "peak_rss_kb", "wall_ms"}

def strip_volatile(value):
    if isinstance(value, dict):
        return {key: strip_volatile(item) for key, item in value.items() if key not in volatile}
    if isinstance(value, list):
        return [strip_volatile(item) for item in value]
    return value

left = {path.name: path for path in (resumed / "segments").glob("*.segment")}
right = {path.name: path for path in (direct / "segments").glob("*.segment")}
if left.keys() != right.keys() or len(left) != 2:
    raise SystemExit("normal-cadence runs did not produce the same two yearly segments")

def segment_status(path):
    for line in (path / "segment.meta").read_text().splitlines():
        if line.startswith("status="):
            return line.split("=", 1)[1]
    raise AssertionError(f"missing segment status in {path}")

first = "segment-0-43200-0.segment"
second = "segment-43200-86400-0.segment"
if segment_status(left[first]) != "complete" or segment_status(right[first]) != "year":
    raise SystemExit("intermediate-year status is not scoped to the experiment horizon")
if segment_status(left[second]) != "complete" or segment_status(right[second]) != "complete":
    raise SystemExit("final-year segment was not marked complete")

for segment_name in sorted(left):
    a, b = left[segment_name], right[segment_name]
    files_a = {path.name for path in a.iterdir() if path.is_file()}
    files_b = {path.name for path in b.iterdir() if path.is_file()}
    if files_a != files_b:
        raise SystemExit(f"evidence file inventory differs in {segment_name}")
    for name in sorted(files_a):
        pa, pb = a / name, b / name
        if name == "segment.meta":
            continue  # The first segment's terminal status differs by invocation.
        if name == "seed-47.years.csv":
            def read_years(path):
                with path.open(newline="", encoding="utf-8") as stream:
                    rows = list(csv.DictReader(stream))
                return [{k: v for k, v in row.items() if k not in volatile} for row in rows]
            if read_years(pa) != read_years(pb):
                raise SystemExit(f"stable annual statistics differ in {segment_name}")
        elif name == "seed-47.years.json":
            if strip_volatile(json.loads(pa.read_text())) != strip_volatile(json.loads(pb.read_text())):
                raise SystemExit(f"stable annual JSON statistics differ in {segment_name}")
        elif pa.read_bytes() != pb.read_bytes():
            raise SystemExit(f"evidence differs in {segment_name}/{name}")
PY

# Reopening a completed two-year run must validate every manifest and its final digest.
"$binary" --resume --seed 47 --years 2 --cadence 43200 --output "$scratch/resumed"
"$binary" --resume --seed 47 --years 2 --cadence 43200 --output "$scratch/direct"
# Resume inside year three, both before and after a partial checkpoint.
# Completed-year counters must not be mistaken for the scheduled event year.
PG_PROFILE_PHASES=1 PG_PROFILE_SEGMENTS=1 "$binary" --resume --seed 47 --target-tick 86460 --cadence 43200 --output "$scratch/resumed" 2>"$scratch/partial-profile.log"
PG_PROFILE_PHASES=1 PG_PROFILE_SEGMENTS=1 "$binary" --resume --seed 47 --target-tick 86520 --cadence 43200 --output "$scratch/resumed" 2>>"$scratch/partial-profile.log"
# Each resumed segment must reset its counters and count exactly 60 ticks.
check_profile "$scratch/partial-profile.log" 86400 86460 86520
"$binary" --resume --seed 47 --target-tick 86520 --cadence 43200 --output "$scratch/direct"
cmp "$resumed/checkpoint/full-world.pglf" "$direct/checkpoint/full-world.pglf"
python3 - "$resumed" <<'PY'
import csv
import pathlib
import sys
root = pathlib.Path(sys.argv[1])
for start, end in ((86400, 86460), (86460, 86520)):
    path = root / "segments" / f"segment-{start}-{end}-0.segment" / "seed-47.years.csv"
    with path.open(newline="", encoding="utf-8") as stream:
        rows = list(csv.DictReader(stream))
    assert rows, "missing partial-year evidence"
    for row in rows:
        tick = int(row["tick"])
        if tick > 86400:
            event_tick = int(row["world_event_tick"])
            assert 86400 < event_tick <= 129600, "wrong calendar event year"
            assert int(row["world_event_evaluated"]) == int(tick >= event_tick)
PY
echo "PASS two-year and partial-year full-engine resume and statistical evidence equivalence"
