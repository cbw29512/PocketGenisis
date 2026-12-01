#!/usr/bin/env bash
# Build and run every P0 regression harness against a PocketGenisis checkout.
# Usage: ./run_all.sh [/path/to/PocketGenisis] [fuzz_cases]
# Exit code: number of nonzero harness executions; 125 = setup/build failure.
# Nonzero execution requires log review; it is not automatically a known defect.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "${1:-$HERE/../..}" && pwd) || exit 125
CASES=${2:-3000}
OUT=${OUT:-$HERE/out}; mkdir -p "$OUT" || exit 125
CXX=${CXX:-g++}
BASE="-std=c++17 -O1 -g -Wall -Wextra -fwrapv -ffp-contract=off -I$REPO -I$REPO/core -I$HERE"
SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined"
echo "repo: $REPO @ $(git -C "$REPO" rev-parse --short HEAD 2>/dev/null || echo unknown)"
fails=0
run() { # name, command...
  local name=$1; shift
  printf '\n=== %s ===\n' "$name"
  "$@" 2>&1 | tee "$OUT/$name.log"; local rc=${PIPESTATUS[0]}
  echo "exit=$rc" | tee -a "$OUT/$name.log"
  [ "$rc" -eq 0 ] || fails=$((fails+1))
}
build() { $CXX $BASE $SAN "$HERE/$1.cpp" -o "$OUT/$1" > "$OUT/$1.build.log" 2>&1 || { echo "BUILD FAILED: $1"; cat "$OUT/$1.build.log"; return 1; }; }
for t in p0_01_birth_ceiling p0_02_lifetime_cap p0_04_founders_only_knowledge p0_05_prerolled_lifespan p0_07_checkpoint_biome_oob p0_07b_checkpoint_fuzz; do
  rm -f "$OUT/$t" || exit 125
  if ! build "$t"; then
    echo "SETUP ERROR: compilation failed; no harness results certified" >&2
    exit 125
  fi
done
run p0_01_birth_ceiling "$OUT/p0_01_birth_ceiling"
run p0_02_lifetime_cap "$OUT/p0_02_lifetime_cap"
run p0_03_fixed_device_seed python3 "$HERE/p0_03_fixed_device_seed.py" "$REPO"
run p0_04_founders_only_knowledge "$OUT/p0_04_founders_only_knowledge"
run p0_05_prerolled_lifespan "$OUT/p0_05_prerolled_lifespan"
run p0_06_trial_profile_not_persistable bash "$HERE/p0_06_trial_profile_not_persistable.sh" "$REPO"
run p0_07_checkpoint_biome_oob "$OUT/p0_07_checkpoint_biome_oob"
run p0_07_checkpoint_biome_oob_step "$OUT/p0_07_checkpoint_biome_oob" --step
run p0_07b_checkpoint_fuzz "$OUT/p0_07b_checkpoint_fuzz" "$CASES" 12345
run p0_08_rules_identity bash "$HERE/p0_08_rules_identity.sh" "$REPO"
printf '\n%d harness(es) returned nonzero (inspect logs for cause)\n' "$fails"
exit $fails
