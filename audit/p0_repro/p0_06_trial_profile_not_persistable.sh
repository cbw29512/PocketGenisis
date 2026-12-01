#!/usr/bin/env bash
# P0-6 (audit D6): the full-feature Elecrow genesis-trial profile cannot be
# saved. Compile a translation unit that includes the integrated checkpoint
# codec with the exact -D flags of [env:elecrow_s3_genesis_trial]
# (benchmarks/elecrow/platformio.ini:187-256). storage/integrated_checkpoint.hpp:1-70
# rejects ~40 of those probes with #error.
# EXPECTED after fix: the production rules profile (all adopted mechanics)
# compiles together with the checkpoint codec and round-trips (encode->decode
# ->identical state). Exit 0 = fixed, 1 = defect reproduced, 2 = setup error.
set -u
REPO=${1:-../../PocketGenisis}
INI="$REPO/benchmarks/elecrow/platformio.ini"
[ -f "$INI" ] || { echo "SETUP ERROR: $INI missing"; exit 2; }
FLAGS=$(awk '/^\[env:elecrow_s3_genesis_trial\]/{f=1;next} /^\[env:/{f=0} f' "$INI" | grep -oE -- '-DPG_[A-Z0-9_]+' | grep -v 'PG_ELECROW_GENESIS_TRIAL' | tr '\n' ' ')
N=$(echo $FLAGS | wc -w)
TMP=$(mktemp -d)
cat > "$TMP/roundtrip.cpp" <<'CPP'
#include "storage/integrated_checkpoint.hpp"
#include <memory>
int main(){
  auto sim=std::make_unique<genesis::integrated::Simulation>();
  if(!sim->create(43))return 2;
  for(int i=0;i<600;++i) if(!sim->step(60)) return 2;
  auto bytes=genesis::storage::integrated_checkpoint::encode(*sim,1);
  auto d=genesis::storage::integrated_checkpoint::decode(bytes);
  if(!d.simulation) return 1;
  auto again=genesis::storage::integrated_checkpoint::encode(*d.simulation,1);
  return again==bytes?0:1;
}
CPP
echo "EXPECTED: genesis-trial rules ($N probe flags) compile with the checkpoint codec and round-trip"
if g++ -std=c++17 -O1 -fwrapv -ffp-contract=off $FLAGS -I"$REPO" -I"$REPO/core" "$TMP/roundtrip.cpp" -o "$TMP/rt" 2> "$TMP/err"; then
  if "$TMP/rt"; then echo "ACTUAL:   compiled and round-tripped"; echo "RESULT:   PASS"; rm -rf "$TMP"; exit 0; fi
  echo "ACTUAL:   compiled but round-trip failed (exit $?)"; echo "RESULT:   FAIL (defect reproduced)"; exit 1
fi
ERRS=$(grep -c '#error' "$TMP/err")
echo "ACTUAL:   compile rejected by $ERRS #error guard(s):"
grep -oE '#error "[^"]+"' "$TMP/err" | sort -u | sed 's/^/          /'
echo "RESULT:   FAIL (defect reproduced)"; rm -rf "$TMP"; exit 1
