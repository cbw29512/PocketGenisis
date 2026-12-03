#!/usr/bin/env bash
set -euo pipefail
# Separate processes exercise actual restart and disk I/O, not just in-memory restoration.
binary=${1:?supply the compiled lab-full-replay binary}
scratch=$(mktemp -d)
trap 'rm -rf -- "$scratch"' EXIT
trap 'echo "Full-engine replay smoke failed at line $LINENO" >&2' ERR
for seed in 1 2 3; do
    direct="$scratch/direct-$seed"
    resumed="$scratch/resumed-$seed"
    mkdir "$direct" "$resumed"
    "$binary" create "$direct" "$seed" 240 60
    "$binary" create "$resumed" "$seed" 120 60
    "$binary" resume "$resumed" "$seed" 240 60
    cmp "$direct/full-world.pglf" "$resumed/full-world.pglf"
    # Failed resume or accidental recreate must leave committed bytes unchanged.
    if "$binary" resume "$resumed" "$seed" 100 60; then exit 1; fi
    if "$binary" resume "$resumed" "$seed" 300 61; then exit 1; fi
    if "$binary" create "$resumed" "$seed" 300 60; then exit 1; fi
    cmp "$direct/full-world.pglf" "$resumed/full-world.pglf"
    echo "PASS full-engine process restart seed=$seed tick=240"
done
