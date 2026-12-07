#!/usr/bin/env bash
set -euo pipefail
binary=${1:?compiled isolated conflict profile required}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Conflict segment qualification failed at line $LINENO" >&2' ERR
"$binary" --seed 47 --target-tick 600 --cadence 43200 --output "$scratch"
"$binary" --resume --seed 47 --target-tick 1200 --cadence 43200 --output "$scratch"
root="$scratch/seed-47"
python3 lab/audit_demographic_prefix.py "$root" --through-tick 1200 >"$scratch/audit.json"
python3 - "$scratch/audit.json" <<'PY'
import json
import sys
from pathlib import Path
data = json.loads(Path(sys.argv[1]).read_text())
assert "conflict_evidence" in data
assert data["conflict_evidence"]["fatalities"] == data["violence_deaths"]
coverage = data["conflict_evidence"]["pulse_coverage"]
assert coverage["pulses"] == 2
assert coverage["late_pairs"] == data["conflict_evidence"]["opportunities"]
PY
checkpoint="$root/checkpoint/full-world.pglf"
hash=$(sha256sum "$checkpoint")
segment="$root/segments/segment-600-1200-0.segment"
for suffix in conflicts conflict-pulses; do
file="$segment/seed-47.$suffix.csv"
cp "$file" "$scratch/saved.csv"
cp "$segment/segment.meta" "$scratch/saved.meta"
rm "$file"
# A manifest with a required evidence file deliberately omitted must fail.
python3 - "$segment/segment.meta" "$(basename "$file")" <<'PY'
from pathlib import Path
import sys
path = Path(sys.argv[1])
meta = dict(line.split("=", 1) for line in path.read_text().splitlines())
count = int(meta.pop("file_count"))
rows = []
for i in range(count):
    row = {key: meta.pop(f"file_{i}_{key}") for key in ("name","bytes","crc32")}
    if row["name"] != sys.argv[2]:
        rows.append(row)
assert len(rows) == count-1
meta["file_count"] = str(len(rows))
for i, row in enumerate(rows):
    for key, value in row.items():
        meta[f"file_{i}_{key}"] = value
path.write_text("".join(f"{key}={value}\n" for key, value in meta.items()))
PY
if "$binary" --resume --seed 47 --target-tick 1200 --cadence 43200 --output "$scratch"; then
    echo "missing conflict evidence accepted" >&2
    exit 1
fi
test "$hash" = "$(sha256sum "$checkpoint")"
cp "$scratch/saved.csv" "$file"
cp "$scratch/saved.meta" "$segment/segment.meta"
"$binary" --resume --seed 47 --target-tick 1200 --cadence 43200 --output "$scratch"
test "$hash" = "$(sha256sum "$checkpoint")"
cmp "$file" "$scratch/saved.csv"
done
echo "PASS live profile, committed conflict evidence, independent audit and restart"
