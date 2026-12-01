#!/usr/bin/env bash
# Build the same TU twice: default persistable rules, and default + one
# rule-changing probe that the checkpoint does not version. Save with one,
# load with the other. EXPECTED after fix: the reader rejects a world written
# under different rules (rules manifest/hash mismatch). Exit 0 fixed, 1 defect.
set -u
HERE=$(cd "$(dirname "$0")" && pwd); REPO=$(cd "${1:-$HERE/../..}" && pwd) || exit 2
OUT=${OUT:-$HERE/out}; mkdir -p "$OUT" || exit 2
rm -f "$OUT/default.pgci" "$OUT/probe.pgci" || exit 2
F="-std=c++17 -O2 -fwrapv -ffp-contract=off -I$REPO -I$REPO/core"
PROBE=${PROBE:-PG_WILDLIFE_BREEDING_PROBE}
g++ $F "$HERE/p0_08_rules_identity.cpp" -o "$OUT/p0_08_default" || exit 2
g++ $F -D$PROBE "$HERE/p0_08_rules_identity.cpp" -o "$OUT/p0_08_probe" || exit 2
"$OUT/p0_08_default" write "$OUT/default.pgci" 43200 || exit 2
"$OUT/p0_08_probe" write "$OUT/probe.pgci" 43200 || exit 2
cmp -s "$OUT/default.pgci" "$OUT/probe.pgci" && { echo "SETUP: probe did not change state"; exit 2; }
# Positive controls: a reader must accept its own valid checkpoint.
"$OUT/p0_08_default" read "$OUT/default.pgci"; own_default=$?
"$OUT/p0_08_probe" read "$OUT/probe.pgci"; own_probe=$?
if [ "$own_default" != 1 ] || [ "$own_probe" != 1 ]; then
  echo "SETUP ERROR: same-rules checkpoint was not accepted" >&2
  exit 2
fi
echo "EXPECTED: a build with -D$PROBE rejects a default-rules save (and vice versa)"
"$OUT/p0_08_probe" read "$OUT/default.pgci"; a=$?
"$OUT/p0_08_default" read "$OUT/probe.pgci"; b=$?
if { [ "$a" != 0 ] && [ "$a" != 1 ]; } || { [ "$b" != 0 ] && [ "$b" != 1 ]; }; then
  echo "SETUP ERROR: unexpected reader exit ($a, $b)" >&2
  exit 2
fi
echo "ACTUAL:   probe-build accepts default save: $([ $a = 1 ] && echo yes || echo no); default-build accepts probe save: $([ $b = 1 ] && echo yes || echo no)"
if [ $a = 1 ] || [ $b = 1 ]; then echo "RESULT:   FAIL (defect reproduced)"; exit 1; fi
echo "RESULT:   PASS"; exit 0
