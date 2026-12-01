#!/usr/bin/env bash
# Parallel, continue-on-failure replica of scripts/test-host.sh flags
cd /workspace/audits/PocketGenisis
out=/workspace/audits/pg_scratch/tests; mkdir -p $out/bin $out/log
wrap=" advanced_geology_test terrain_probe_test terrain_ecology_test freshwater_test soil_fertility_test fatigue_test world_admission_test hydrology_test integrated_world_test host_identified_slots_test identified_slots_test identified_checkpoint_test integrated_recovery_test integrated_checkpoint_test host_integrated_archive_test integrated_history_validation_test shelter_condition_test mortal_farming_test settled_founder_test calibrated_gestation_test civilization_beta_test housing_occupancy_test building_upkeep_test stone_tool_benefit_test infant_care_migration_test winter_forage_test "
one() { src=$1; name=$(basename $src .cpp); extra=""; [[ "$wrap" == *" $name "* ]] && extra="-fwrapv -ffp-contract=off"
 s=$(date +%s.%N)
 if ! g++ -std=c++17 -Wall -Wextra -Werror -pedantic $extra -fsanitize=undefined -fno-sanitize-recover=undefined -Icore $src -o $out/bin/$name > $out/log/$name.build 2>&1; then echo "$name BUILD_FAIL" ; return; fi
 m=$(date +%s.%N)
 if timeout 1800 $out/bin/$name > $out/log/$name.run 2>&1; then r=PASS; else r="FAIL($?)"; fi
 e=$(date +%s.%N); printf "%s %s build=%.1fs run=%.1fs\n" $name $r $(echo "$m-$s"|bc) $(echo "$e-$m"|bc)
}
export -f one; export out wrap
ls tests/*_test.cpp | xargs -P7 -I{} bash -c 'one {}' > $out/results.txt
echo DONE >> $out/results.txt
