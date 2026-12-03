#!/usr/bin/env bash
set -euo pipefail
binary=${1:?supply the compiled lab-full-engine binary}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Full-engine evidence resume test failed at line $LINENO" >&2' ERR
mkdir -p "$scratch/resumed" "$scratch/direct"

"$binary" --seed 47 --target-tick 120 --cadence 60 --output "$scratch/resumed"
"$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"
"$binary" --seed 47 --target-tick 240 --cadence 60 --output "$scratch/direct"

resumed="$scratch/resumed/seed-47"
direct="$scratch/direct/seed-47"
cmp "$resumed/checkpoint/full-world.pglf" "$direct/checkpoint/full-world.pglf"
test -f "$resumed/segments/segment-0-120-0.segment/seed-47.events.csv"
test -f "$resumed/segments/segment-120-240-0.segment/seed-47.events.csv"
test -f "$direct/segments/segment-0-240-0.segment/seed-47.events.csv"

checkpoint_hash=$(sha256sum "$resumed/checkpoint/full-world.pglf")
event_hash=$(sha256sum "$resumed/segments/segment-0-120-0.segment/seed-47.events.csv")
if "$binary" --resume --seed 47 --target-tick 100 --cadence 60 --output "$scratch/resumed"; then
    echo "backward target was accepted" >&2
    exit 1
fi
if "$binary" --resume --seed 47 --target-tick 240 --cadence 43200 --output "$scratch/resumed"; then
    echo "foreign cadence was accepted" >&2
    exit 1
fi
if "$binary" --seed 47 --target-tick 300 --cadence 60 --output "$scratch/resumed"; then
    echo "implicit overwrite was accepted" >&2
    exit 1
fi
test "$checkpoint_hash" = "$(sha256sum "$resumed/checkpoint/full-world.pglf")"
test "$event_hash" = "$(sha256sum "$resumed/segments/segment-0-120-0.segment/seed-47.events.csv")"

# Simulate two interrupted publications after the last committed checkpoint.
profile=$(sed -n 's/^profile_identity=//p' "$resumed/run.meta")
mkdir "$resumed/segments/segment-240-360-8.segment"
cat > "$resumed/segments/segment-240-360-8.segment/segment.meta" <<EOF
schema=1
requested_seed=47
accepted_seed=47
cadence=60
source_revision=$(sed -n 's/^source_revision=//p' "$resumed/run.meta")
profile_identity=$profile
start_tick=240
end_tick=360
peak=2
status=checkpoint
EOF
mkdir "$resumed/segments/segment-240-360-9.pending"
"$binary" --resume --seed 47 --target-tick 240 --cadence 60 --output "$scratch/resumed"
test -d "$resumed/segments/segment-240-360-8.segment.orphaned"
test -d "$resumed/segments/segment-240-360-9.pending.orphaned"
test "$checkpoint_hash" = "$(sha256sum "$resumed/checkpoint/full-world.pglf")"
echo "PASS full-engine checkpoint resume, immutable evidence segments and orphan recovery"
