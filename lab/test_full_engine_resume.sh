#!/usr/bin/env bash
set -euo pipefail
binary=${1:?supply the compiled lab-full-engine binary}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Full-engine evidence resume test failed at line $LINENO" >&2' ERR
mkdir -p "$scratch/resumed" "$scratch/direct"
"$binary" --seed 47 --target-tick 120 --cadence 60 --output "$scratch/resumed"
resumed="$scratch/resumed/seed-47"
direct="$scratch/direct/seed-47"
first="$resumed/segments/segment-0-120-0.segment"
find "$first" -type f -print0 | sort -z | xargs -0 sha256sum >"$scratch/first-segment.sha256"
"$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"
"$binary" --seed 47 --target-tick 240 --cadence 60 --output "$scratch/direct"
cmp "$resumed/checkpoint/full-world.pglf" "$direct/checkpoint/full-world.pglf"
cmp "$resumed/event_spectrum_proposals.csv" "$direct/event_spectrum_proposals.csv"
python3 - "$resumed/event_spectrum_proposals.csv" <<'PY'
import csv
import collections
import sys
with open(sys.argv[1], newline="", encoding="utf-8") as stream:
    rows = list(csv.DictReader(stream))
assert len(rows) == 1000
assert [int(r["face"]) for r in rows] == list(range(1, 1001))
assert len({r["title"] for r in rows}) == 1000
assert sum(int(r["probability_ppm"]) for r in rows) == 1_000_000
assert collections.Counter(r["band"] for r in rows) == {
    "catastrophic": 10, "adverse": 90, "neutral": 800,
    "favorable": 89, "extraordinary": 11,
}
assert all(r["active_in_engine"] == "0" for r in rows)
assert rows[593]["title"] == "Year of the Vorpal Bunny"
assert rows[594]["title"] == "Soothing North Winds"
assert rows[595]["title"] == "Bigfoot Discovered"
PY
sha256sum -c "$scratch/first-segment.sha256"
test -f "$resumed/segments/segment-0-120-0.segment/seed-47.events.csv"
test -f "$resumed/segments/segment-120-240-0.segment/seed-47.events.csv"
test -f "$direct/segments/segment-0-240-0.segment/seed-47.events.csv"

# Compare event histories across the segment boundary, not just final world bytes.
python3 - "$resumed" "$direct" <<'PY'
import csv
import pathlib
import sys

resumed, direct = map(pathlib.Path, sys.argv[1:])

def segments(root):
    return sorted((root / "segments").glob("*.segment"))

def merged(root, suffix, predicate=None):
    header = None
    rows = []
    for segment in segments(root):
        path = segment / ("seed-47" + suffix)
        with path.open(newline="", encoding="utf-8") as stream:
            reader = csv.DictReader(stream)
            if header is None:
                header = reader.fieldnames
            elif header != reader.fieldnames:
                raise AssertionError(f"inconsistent header in {path}")
            rows.extend(row for row in reader if predicate is None or predicate(row))
    return header, rows

# Optional harvest receipts belong to the same immutable evidence profile.
suffixes = [".events.csv", ".research-rolls.csv", ".buildings.csv"]
if (segments(resumed)[0] / "seed-47.animal-harvests.csv").exists():
    suffixes.append(".animal-harvests.csv")
if (segments(resumed)[0] / "seed-47.personality-events.csv").exists():
    suffixes.append(".personality-events.csv")
for suffix in suffixes:
    if merged(resumed, suffix) != merged(direct, suffix):
        raise SystemExit(f"resumed {suffix} history differs from uninterrupted history")

pixel_events = lambda row: row["event"] in ("birth", "death")
if merged(resumed, ".pixels.csv", pixel_events) != merged(direct, ".pixels.csv", pixel_events):
    raise SystemExit("Pixel birth/death history differs after resume")
pixel_samples = lambda row: row["event"] == "sample" and row["tick"] in ("0", "240")
if merged(resumed, ".pixels.csv", pixel_samples) != merged(direct, ".pixels.csv", pixel_samples):
    raise SystemExit("matching Pixel snapshots differ after resume")

snapshots = [".services.csv", ".regions.csv", ".ecology.csv"]
if (segments(resumed)[0] / "seed-47.materials.csv").exists():
    snapshots.append(".materials.csv")
for suffix in snapshots:
    at_common_ticks = lambda row: row["tick"] in ("0", "240")
    if merged(resumed, suffix, at_common_ticks) != merged(direct, suffix, at_common_ticks):
        raise SystemExit(f"matching world snapshots differ in {suffix}")

first_resumed = segments(resumed)[0] / "seed-47.land.csv"
first_direct = segments(direct)[0] / "seed-47.land.csv"
if first_resumed.read_bytes() != first_direct.read_bytes():
    raise SystemExit("seeded terrain/resource evidence changed after resume")
PY

python3 lab/check_building_resume_evidence.py "$resumed" "$direct"

# A committed checkpoint without its final summary must be safely finalizable.
final_meta="$resumed/final-240.meta"
test -s "$final_meta"
rm "$final_meta"
"$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"
test -s "$final_meta"

checkpoint_hash=$(sha256sum "$resumed/checkpoint/full-world.pglf")
event_file="$first/seed-47.events.csv"
event_hash=$(sha256sum "$event_file")

# Missing root provenance must fail closed and must not be recreated.
mv "$resumed/run.meta" "$scratch/run.meta.saved"
if "$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"; then
    echo "missing run metadata was accepted" >&2; exit 1
fi
test ! -e "$resumed/run.meta"
mv "$scratch/run.meta.saved" "$resumed/run.meta"

# Missing static catalogs and missing/corrupt committed evidence must also fail closed.
mv "$resumed/event_catalog.csv" "$scratch/event_catalog.saved"
if "$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"; then
    echo "missing event catalog was accepted" >&2; exit 1
fi
test ! -e "$resumed/event_catalog.csv"
mv "$scratch/event_catalog.saved" "$resumed/event_catalog.csv"

# The separately labeled proposal catalog must also remain immutable.
mv "$resumed/event_spectrum_proposals.csv" "$scratch/spectrum.saved"
if "$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"; then
    echo "missing spectrum proposal catalog was accepted" >&2; exit 1
fi
test ! -e "$resumed/event_spectrum_proposals.csv"
mv "$scratch/spectrum.saved" "$resumed/event_spectrum_proposals.csv"

mv "$event_file" "$scratch/events.saved"
if "$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"; then
    echo "missing committed event history was accepted" >&2; exit 1
fi
test ! -e "$event_file"
mv "$scratch/events.saved" "$event_file"

# Pending evidence must not be moved during an otherwise rejected resume.
pending_probe="$resumed/segments/segment-240-360-7.pending"
mkdir "$pending_probe"
cp "$event_file" "$scratch/events.backup"
printf 'corruption\n' >>"$event_file"
if "$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"; then
    echo "corrupt committed event history was accepted" >&2; exit 1
fi
test -d "$pending_probe"
test ! -e "$pending_probe.orphaned"
rmdir "$pending_probe"
mv "$scratch/events.backup" "$event_file"

if "$binary" --resume --seed 47 --target-tick 100 --cadence 60 --output "$scratch/resumed"; then
    echo "backward target was accepted" >&2; exit 1
fi
if "$binary" --resume --seed 47 --target-tick 240 --cadence 43200 --output "$scratch/resumed"; then
    echo "foreign cadence was accepted" >&2; exit 1
fi
if "$binary" --seed 47 --target-tick 300 --cadence 60 --output "$scratch/resumed"; then
    echo "implicit overwrite was accepted" >&2; exit 1
fi
test "$checkpoint_hash" = "$(sha256sum "$resumed/checkpoint/full-world.pglf")"
test "$event_hash" = "$(sha256sum "$event_file")"

# Simulate a published segment and a pending segment ahead of the checkpoint.
profile=$(sed -n 's/^profile_identity=//p' "$resumed/run.meta")
rules=$(sed -n 's/^rules_id=//p' "$resumed/run.meta")
mechanics=$(sed -n 's/^mechanic_bits=//p' "$resumed/run.meta")
revision=$(sed -n 's/^source_revision=//p' "$resumed/run.meta")
mkdir "$resumed/segments/segment-240-360-8.segment"
cat >"$resumed/segments/segment-240-360-8.segment/segment.meta" <<EOF
schema=2
requested_seed=47
accepted_seed=47
cadence=60
source_revision=$revision
profile_identity=$profile
rules_id=$rules
mechanic_bits=$mechanics
start_tick=240
end_tick=360
peak=2
status=year
metrics_scope=segment
EOF
mkdir "$resumed/segments/segment-240-360-9.pending"
"$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"
test -d "$resumed/segments/segment-240-360-8.segment.orphaned"
test -d "$resumed/segments/segment-240-360-9.pending.orphaned"
test "$checkpoint_hash" = "$(sha256sum "$resumed/checkpoint/full-world.pglf")"
echo "PASS full-engine state, immutable evidence, checksums and interrupted-run recovery"