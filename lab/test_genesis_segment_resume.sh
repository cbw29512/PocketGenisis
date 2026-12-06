#!/usr/bin/env bash
set -euo pipefail
binary=${1:?supply compiled immediate-Genesis runner}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Genesis segment qualification failed at line $LINENO" >&2' ERR
"$binary" --seed 47 --target-tick 120 --cadence 43200 --output "$scratch"
root="$scratch/seed-47"
segment="$root/segments/segment-0-120-0.segment"
file="$segment/seed-47.genesis-events.csv"
checkpoint="$root/checkpoint/full-world.pglf"
python3 - "$segment" <<'PY'
import csv
import pathlib
import sys
root = pathlib.Path(sys.argv[1])
def read(suffix):
    with (root / ("seed-47." + suffix + ".csv")).open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))
assert read("genesis-events") == [{"tick":"0","generation_id":"3","generation_number":"1",
                                  "created":"20","reason":"initial_genesis"}]
people = read("pixels")
creations = [p for p in people if p["event"] == "creation"]
assert len(creations) == 20
assert {int(p["pixel_id"]) for p in creations} == set(range(3,23))
assert all(p["tick"] == "0" and p["genesis_generation_id"] == "3" and
           p["initial_age_years"] == "18" and p["parent1"] == "1" and
           p["parent2"] == "2" for p in creations)
for row in read("years"):
    assert int(row["living"]) + int(row["deaths"]) == 2 + int(row["births"]) + int(row["created"])
    assert int(row["created"]) == 20 * int(row["genesis_count"])
assert read("years")[0]["births"] == "0"
PY
hash=$(sha256sum "$checkpoint")
cp "$file" "$scratch/saved.csv"
cp "$segment/segment.meta" "$scratch/saved.meta"
rm "$file"
# Remove the entry from the manifest too; a self-consistent incomplete
# manifest still cannot omit required creation evidence.
python3 - "$segment/segment.meta" <<'PY'
import pathlib
import sys
p = pathlib.Path(sys.argv[1])
meta = dict(line.split("=",1) for line in p.read_text().splitlines())
count = int(meta.pop("file_count"))
rows = []
for i in range(count):
    row = {key:meta.pop(f"file_{i}_{key}") for key in ("name","bytes","crc32")}
    if row["name"] != "seed-47.genesis-events.csv":
        rows.append(row)
assert len(rows) == count-1
meta["file_count"] = str(len(rows))
for i,row in enumerate(rows):
    for key,value in row.items():
        meta[f"file_{i}_{key}"] = value
p.write_text("".join(f"{key}={value}\n" for key,value in meta.items()))
PY
if "$binary" --resume --seed 47 --target-tick 120 --cadence 43200 --output "$scratch"; then
    echo "missing Genesis evidence accepted" >&2;exit 1
fi
test "$hash" = "$(sha256sum "$checkpoint")"
cp "$scratch/saved.csv" "$file"
cp "$scratch/saved.meta" "$segment/segment.meta"
"$binary" --resume --seed 47 --target-tick 120 --cadence 43200 --output "$scratch"
test "$hash" = "$(sha256sum "$checkpoint")"
cmp "$file" "$scratch/saved.csv"
echo "PASS initial creation evidence, population accounting, missing evidence refusal and resume"
