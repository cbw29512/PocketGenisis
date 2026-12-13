#!/usr/bin/env bash
set -euo pipefail

# Keep the full-engine economy and composite checkpoint codecs in the host suite.
# Use a temporary output directory so tests never leave binaries in the source tree.
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.."
build_dir=$(mktemp -d)
trap 'rm -rf -- "$build_dir"' EXIT
trap 'echo "Host test failed at line $LINENO" >&2' ERR
for source in tests/*_test.cpp; do
    name=$(basename "$source" .cpp)
    echo "== $name =="
    # FastNoiseLite's audited Perlin hash uses intentional signed wrap.
    # Apply flags only to the isolated candidate; keep all other tests strict.
    extra=()
    if [[ "$name" == advanced_geology_test || "$name" == terrain_probe_test || "$name" == terrain_ecology_test || "$name" == freshwater_test || "$name" == soil_fertility_test || "$name" == fatigue_test || "$name" == world_admission_test || "$name" == hydrology_test || "$name" == integrated_world_test || "$name" == golden_persistable_test || "$name" == host_identified_slots_test || "$name" == identified_slots_test || "$name" == identified_checkpoint_test || "$name" == integrated_recovery_test || "$name" == integrated_checkpoint_test || "$name" == host_integrated_archive_test || "$name" == integrated_history_validation_test || "$name" == shelter_condition_test || "$name" == mortal_farming_test || "$name" == settled_founder_test || "$name" == calibrated_gestation_test || "$name" == civilization_beta_test || "$name" == housing_occupancy_test || "$name" == building_upkeep_test || "$name" == stone_tool_benefit_test || "$name" == infant_care_migration_test || "$name" == winter_forage_test || "$name" == rules_admission_test || "$name" == lab_full_engine_test || "$name" == lab_full_checkpoint_test || "$name" == lab_full_host_checkpoint_test || "$name" == lab_full_history_test || "$name" == lab_full_archive_checkpoint_test || "$name" == lab_full_fat_slots_test || "$name" == lab_full_fat_history_test || "$name" == lab_full_archive_retirement_test || "$name" == lab_research_state_component_test || "$name" == lab_economy_component_test || "$name" == annual_family_founding_test || "$name" == lab_world_component_test || "$name" == lab_infrastructure_component_test || "$name" == lab_building_identity_test || "$name" == lab_building_evidence_test || "$name" == observer_pixel_status_test || "$name" == observer_structure_art_test || "$name" == terrain_surface_test || "$name" == land_movement_test || "$name" == garden_runtime_test || "$name" == garden_founder_archive_test || "$name" == garden_sanctuary_rules_test || "$name" == garden_sanctuary_research_test || "$name" == garden_legacy_research_gate_test || "$name" == observer_garden_test || "$name" == lab_garden_component_test ]]; then
        extra=(-fwrapv -ffp-contract=off)
    fi
    # The teaching writer uses the same terrain initialization as other lab fixtures.
    if [[ "$name" == lab_teaching_writer_test || "$name" == lab_full_fat_runtime_journal_test || "$name" == lab_disease_history_writer_test || "$name" == lab_planet_endowment_test || "$name" == lab_prospecting_runtime_test || "$name" == lab_material_demand_test || "$name" == lab_service_demand_test || "$name" == lab_carrying_test || "$name" == lab_migration_routes_test || "$name" == lab_seasonal_observation_test || "$name" == lab_cooperative_hunting_test || "$name" == lab_animal_tracking_test || "$name" == lab_forager_test || "$name" == lab_waste_handler_test || "$name" == lab_water_finder_test || "$name" == lab_oral_teaching_test || "$name" == lab_cooking_levels_test || "$name" == lab_wound_levels_test || "$name" == lab_field_logistics_test || "$name" == lab_drying_demand_test || "$name" == lab_soil_demand_test || "$name" == lab_research_demand_test ]]; then extra=(-fwrapv -ffp-contract=off); fi
    if [[ "$name" == terrain_surface_test || "$name" == land_movement_test ]]; then extra+=(-DPG_PHYSICAL_SURFACE_PROBE); fi
    if [[ "$name" == local_conflict_runtime_test ]]; then
        extra=(-O2 -fwrapv -ffp-contract=off
            -DPG_LAB_GENESIS_ORIGIN_EXPERIMENT -DPG_LAB_FAMILY_WINDOW_EXPERIMENT
            -DPG_LAB_WILDLIFE_FATALITY_EXPERIMENT -DPG_LAB_SHARED_HAZARD_EXPERIMENT
            -DPG_LAB_CONFLICT_RUNTIME_EXPERIMENT -DPG_CONFLICT_GATE_FACES=500
            -DPG_CONFLICT_ESCALATION_FACES=500 -DPG_CONFLICT_MAX_DAMAGE=100)
    fi
    if [[ "$name" == lab_full_spectrum_policy_test || "$name" == thermal_survival_test || "$name" == thermal_shelter_test || "$name" == raw_hide_checkpoint_test || "$name" == personality_persistence_test || "$name" == personality_parenthood_test || "$name" == personality_parenthood_writer_test || "$name" == genesis_cohort_test || "$name" == genesis_origin_test || "$name" == genesis_integrated_test || "$name" == genesis_fertility_test || "$name" == genesis_archive_recovery_test ]]; then extra=(-fwrapv -ffp-contract=off); fi
    # Real founding cohort uses the same audited terrain hash as full-lab builds.
    if [[ "$name" == garden_twenty_viable_test || "$name" == family_window_test ]]; then extra=(-O2 -fwrapv -ffp-contract=off); fi
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic "${extra[@]}" \
        -fsanitize=undefined -fno-sanitize-recover=undefined -Icore "$source" -o "$build_dir/$name"
    if [[ "$name" == local_conflict_runtime_test ]]; then
        "$build_dir/$name" "$build_dir/conflict-runtime-fixture"
        PG_CONFLICT_FIXTURE="$build_dir/conflict-runtime-fixture" python3 -m unittest discover -s lab -p test_conflict_replay.py
    elif [[ "$name" == lab_full_fat_runtime_journal_test ]]; then
        "$build_dir/$name"
        # Read the real disposable checkpoint and native attempts through
        # the existing Pixel timeline, not a synthetic observer fixture.
        "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic \
            -fwrapv -ffp-contract=off -fsanitize=undefined -fno-sanitize-recover=undefined \
            -DPG_LAB_MVP_WIRING_EXPERIMENT -DPG_CONFLICT_GATE_FACES=500 \
            -DPG_CONFLICT_ESCALATION_FACES=500 -DPG_CONFLICT_MAX_DAMAGE=100 \
            -Icore tools/observer_full_fat_history.cpp -o "$build_dir/observer-full-fat-history"
        python3 lab/check_full_fat_observatory.py "$build_dir/$name" "$build_dir/observer-full-fat-history"
        "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic \
            -fwrapv -ffp-contract=off -fsanitize=undefined -fno-sanitize-recover=undefined \
            -DPG_LAB_MVP_WIRING_EXPERIMENT -DPG_CONFLICT_GATE_FACES=500 \
            -DPG_CONFLICT_ESCALATION_FACES=500 -DPG_CONFLICT_MAX_DAMAGE=100 \
            -Icore tools/lab_full_fat_engine.cpp -o "$build_dir/lab-full-fat-engine"
        python3 lab/check_full_fat_engine_cli.py "$build_dir/lab-full-fat-engine" "$build_dir/observer-full-fat-history"
    elif [[ "$name" == lab_carrying_test ]]; then
        mkdir "$build_dir/carrying-evidence"
        "$build_dir/$name" "$build_dir/carrying-evidence"
        python3 lab/check_carrying.py "$build_dir/carrying-evidence"
    elif [[ "$name" == lab_migration_routes_test ]]; then
        mkdir "$build_dir/migration-routes-evidence"
        "$build_dir/$name" "$build_dir/migration-routes-evidence"
        python3 lab/check_migration_routes.py "$build_dir/migration-routes-evidence"
    elif [[ "$name" == lab_seasonal_observation_test ]]; then
        mkdir "$build_dir/seasonal-observation-evidence"
        "$build_dir/$name" "$build_dir/seasonal-observation-evidence"
        python3 lab/check_seasonal_observation.py "$build_dir/seasonal-observation-evidence"
    elif [[ "$name" == lab_cooperative_hunting_test ]]; then
        mkdir "$build_dir/cooperative-hunting-evidence"
        "$build_dir/$name" "$build_dir/cooperative-hunting-evidence"
        python3 lab/check_cooperative_hunting.py "$build_dir/cooperative-hunting-evidence"
    elif [[ "$name" == lab_animal_tracking_test ]]; then
        mkdir "$build_dir/animal-tracking-evidence"
        "$build_dir/$name" "$build_dir/animal-tracking-evidence"
        python3 lab/check_animal_tracking.py "$build_dir/animal-tracking-evidence"
    elif [[ "$name" == lab_forager_test ]]; then
        mkdir "$build_dir/forager-evidence"
        "$build_dir/$name" "$build_dir/forager-evidence"
        python3 lab/check_forager.py "$build_dir/forager-evidence"
    elif [[ "$name" == lab_waste_handler_test ]]; then
        mkdir "$build_dir/waste-handler-evidence"
        "$build_dir/$name" "$build_dir/waste-handler-evidence"
        python3 lab/check_waste_handler.py "$build_dir/waste-handler-evidence"
    elif [[ "$name" == lab_water_finder_test ]]; then
        mkdir "$build_dir/water-finder-evidence"
        "$build_dir/$name" "$build_dir/water-finder-evidence"
        python3 lab/check_water_finder.py "$build_dir/water-finder-evidence"
    elif [[ "$name" == lab_oral_teaching_test ]]; then
        mkdir "$build_dir/oral-teaching-evidence"
        "$build_dir/$name" "$build_dir/oral-teaching-evidence"
        python3 lab/check_paid_teaching.py "$build_dir/oral-teaching-evidence"
    elif [[ "$name" == lab_wound_levels_test ]]; then
        mkdir "$build_dir/wound-levels-evidence"
        "$build_dir/$name" "$build_dir/wound-levels-evidence"
        python3 lab/check_recovery_runtime.py "$build_dir/wound-levels-evidence"
    elif [[ "$name" == lab_material_demand_test ]]; then
        mkdir "$build_dir/material-demand-evidence"
        "$build_dir/$name" "$build_dir/material-demand-evidence"
        python3 lab/check_material_demand.py "$build_dir/material-demand-evidence"
    elif [[ "$name" == lab_prospecting_runtime_test ]]; then
        mkdir "$build_dir/prospecting-evidence"
        "$build_dir/$name" "$build_dir/prospecting-evidence"
        python3 lab/check_prospecting_runtime.py "$build_dir/prospecting-evidence"
    elif [[ "$name" == lab_disease_history_writer_test ]]; then
        "$build_dir/$name" "$build_dir/disease-history"
        python3 lab/check_disease_history_writer.py "$build_dir/disease-history"
    elif [[ "$name" == lab_teaching_writer_test ]]; then
        # Supply the CSV output prefix required by the real writer fixture.
        "$build_dir/$name" "$build_dir/teaching-fixture"
    else
        "$build_dir/$name"
    fi
done

# Explicitly qualify statistical primitives outside the legacy test glob.
for name in probability annual_research; do
    echo "== regression/$name =="
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror -pedantic \
        -fsanitize=address,undefined -fno-sanitize-recover=all \
        -Icore "tests/regression/$name.cpp" -o "$build_dir/regression-$name"
    "$build_dir/regression-$name"
done

# Qualify the real multi-process state replay path before lab calibration.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -fsanitize=undefined -fno-sanitize-recover=undefined -Icore tools/lab_full_replay.cpp -o "$build_dir/lab-full-replay"
bash lab/test_full_resume.sh "$build_dir/lab-full-replay"

# Qualify the integrated full-engine runner and its immutable evidence resume path.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -fsanitize=undefined -fno-sanitize-recover=undefined -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-full-engine"
bash lab/test_full_engine_resume.sh "$build_dir/lab-full-engine"
bash lab/test_full_engine_year_resume.sh "$build_dir/lab-full-engine"

# Compile the entire opt-in runner and qualify its separate evidence/checkpoint profile.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_FAMILY_WINDOW_EXPERIMENT -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-family-window"
bash lab/test_full_engine_year_resume.sh "$build_dir/lab-family-window"

# Isolated higher baseline: same window, eligibility, and seeded draws.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tests/family_window_test.cpp -o "$build_dir/family-window-higher-test"
"$build_dir/family-window-higher-test"
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_FAMILY_WINDOW_EXPERIMENT -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT \
    -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-family-higher"
bash lab/test_full_engine_year_resume.sh "$build_dir/lab-family-higher"

# Compile the separate thermal experiment and exercise the existing resume transaction.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_THERMAL_EXPERIMENT -DPG_LAB_HARVEST_EVIDENCE -DPG_LAB_RAW_HIDE_EXPERIMENT -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-thermal"
bash lab/test_full_engine_resume.sh "$build_dir/lab-thermal"

# Qualify the actual personality-enabled segmented runner, not just the codec fixture.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT -DPG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT \
    -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-personality"
bash lab/test_full_engine_resume.sh "$build_dir/lab-personality"
bash lab/test_personality_segment_resume.sh "$build_dir/lab-personality"

# Qualify the actual Genesis full-engine runner with the existing normal-cadence replay.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_GENESIS_ORIGIN_EXPERIMENT -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-genesis"
bash lab/test_full_engine_year_resume.sh "$build_dir/lab-genesis"
bash lab/test_genesis_segment_resume.sh "$build_dir/lab-genesis"

# Run identical age-gate fixture against both conception scheduling paths.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_FAMILY_WINDOW_EXPERIMENT -DPG_LAB_HIGHER_FERTILITY_EXPERIMENT \
    -fsanitize=undefined -fno-sanitize-recover=undefined -Icore \
    tests/genesis_fertility_test.cpp -o "$build_dir/genesis-fertility-window"
"$build_dir/genesis-fertility-window"

# Combined profile: reuse existing replay and evidence regression entry points.
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off \
    -DPG_LAB_GENESIS_ORIGIN_EXPERIMENT -DPG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT \
    -DPG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT -fsanitize=undefined -fno-sanitize-recover=undefined \
    -Icore tools/lab_full_engine.cpp -o "$build_dir/lab-genesis-personality"
bash lab/test_genesis_segment_resume.sh "$build_dir/lab-genesis-personality"
bash lab/test_personality_segment_resume.sh "$build_dir/lab-genesis-personality"

# Validate the read-only experimental observatory export and building history.
python3 -m unittest discover -s lab -p 'test_observatory*.py'
# The complete design graph must cover all approved technologies without
# treating catalog entries as operational. No simulation is run here.
python3 -m unittest lab.test_economy_graph
