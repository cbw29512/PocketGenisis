#!/usr/bin/env bash
# P0-8: four ecology profiles, all ordered writer/reader pairs.
# Exit 0 = pass, 1 = compatibility defect, 2 = setup failure.
set -u
HERE=$(cd "$(dirname "$0")" && pwd) || exit 2
REPO=$(cd "${1:-$HERE/../..}" && pwd) || exit 2
OUT=$(mktemp -d) || exit 2
trap 'rm -rf "$OUT"' EXIT
profiles=(default breeding habitat both)
for profile in "${profiles[@]}"; do
  flags=()
  case "$profile" in
    breeding) flags+=(-DPG_WILDLIFE_BREEDING_PROBE);;
    habitat) flags+=(-DPG_HABITAT_ECOLOGY_PROBE);;
    both) flags+=(-DPG_WILDLIFE_BREEDING_PROBE -DPG_HABITAT_ECOLOGY_PROBE);;
  esac
  g++ -std=c++17 -O2 -fwrapv -ffp-contract=off -I"$REPO" -I"$REPO/core" "${flags[@]}" "$HERE/p0_08_rules_identity.cpp" -o "$OUT/$profile" || exit 2
  "$OUT/$profile" write "$OUT/$profile.pgci" 43200 || exit 2
done
failures=0
checks=0
for reader in "${profiles[@]}"; do
  for writer in "${profiles[@]}"; do
    "$OUT/$reader" read "$OUT/$writer.pgci"
    actual=$?
    if [[ "$actual" != 0 && "$actual" != 1 ]]; then
      echo "SETUP ERROR: $reader reading $writer returned $actual" >&2
      exit 2
    fi
    expected=0
    [[ "$reader" == "$writer" ]] && expected=1
    checks=$((checks + 1))
    if [[ "$actual" != "$expected" ]]; then
      echo "FAIL: reader=$reader writer=$writer expected=$expected actual=$actual" >&2
      failures=$((failures + 1))
    fi
  done
done
echo "P0-8 ecology matrix: checks=$checks failures=$failures"
[[ "$checks" == 16 ]] || exit 2
[[ "$failures" == 0 ]] || exit 1
