#!/usr/bin/env bash
set -euo pipefail
binary=${1:?supply the personality-enabled full-engine binary}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Personality segment qualification failed at line $LINENO" >&2' ERR
"$binary" --seed 47 --target-tick 120 --cadence 60 --output "$scratch"
root="$scratch/seed-47"
segment="$root/segments/segment-0-120-0.segment"
file="$segment/seed-47.personality-events.csv"
checkpoint="$root/checkpoint/full-world.pglf"
test -s "$file"
grep -q '^personality_law_version=2$' "$root/run.meta"
grep -q '^parenthood_policy_version=1$' "$root/run.meta"
hash=$(sha256sum "$checkpoint")
cp "$file" "$scratch/experience.saved"
cp "$segment/segment.meta" "$scratch/manifest.saved"
resume(){
    "$binary" --resume --seed 47 --target-tick 120 --cadence 60 --output "$scratch"
}
reject(){
    if resume; then
        echo "invalid personality evidence accepted" >&2; exit 1
    fi
    test "$hash" = "$(sha256sum "$checkpoint")"
}
# A corrupt file and an omitted required file must both fail closed.
printf 'corruption\n' >>"$file"
reject
cp "$scratch/experience.saved" "$file"
rm "$file"
reject
# Simulate an incomplete but internally consistent manifest, not just a
# stale CRC. Required experience evidence must still be present.
python3 - "$segment/segment.meta" <<'PY'
import pathlib
import sys
p = pathlib.Path(sys.argv[1])
meta = dict(line.split("=", 1) for line in p.read_text().splitlines())
n = int(meta.pop("file_count"))
rows = []
for i in range(n):
    row = {key: meta.pop(f"file_{i}_{key}") for key in ("name", "bytes", "crc32")}
    if row["name"] != "seed-47.personality-events.csv":
        rows.append(row)
assert len(rows) == n - 1
meta["file_count"] = str(len(rows))
for i, row in enumerate(rows):
    for key, value in row.items():
        meta[f"file_{i}_{key}"] = value
p.write_text("".join(f"{key}={value}\n" for key, value in meta.items()))
PY
reject
cp "$scratch/experience.saved" "$file"
cp "$scratch/manifest.saved" "$segment/segment.meta"
resume
test "$hash" = "$(sha256sum "$checkpoint")"
cmp "$file" "$scratch/experience.saved"
python3 lab/audit_personality_prefix.py "$root" --through-tick 120
echo "PASS personality-enabled full-engine required evidence and unchanged checkpoint on refusal"
