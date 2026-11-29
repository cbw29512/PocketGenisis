FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends g++ python3 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY core/ core/
COPY storage/ storage/
COPY tools/persistent_world.cpp tools/
COPY third_party/ third_party/
COPY tools/lab_world.cpp tools/lab_evidence.hpp tools/lab_regional_statistics.hpp tools/
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world && \
    g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-care
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_SHELTER_CONDITION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-shelter
RUN lab-world-shelter 42 120 60 > /tmp/shelter.csv && rm /tmp/shelter.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_MORTAL_APTITUDE_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-aptitude
RUN lab-world-aptitude 42 120 60 > /tmp/aptitude.csv && rm /tmp/aptitude.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_MORTAL_FARMING_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-mortal-farming
RUN lab-world-mortal-farming 42 120 60 > /tmp/mortal-farming.csv && rm /tmp/mortal-farming.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_EXCEPTIONAL_FALL_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-falls
RUN lab-world-falls 42 43200 60 > /tmp/falls.csv && rm /tmp/falls.csv
# Exercise both baseline and care binaries and verify repeatable baseline metrics before deployment.
RUN lab-world 42 120 60 > /tmp/a.csv && lab-world 42 120 60 > /tmp/b.csv && cmp /tmp/a.csv /tmp/b.csv && lab-world-care 42 120 60 > /tmp/c.csv && rm /tmp/a.csv /tmp/b.csv /tmp/c.csv
# Match the device's default resident limits; do not use the 4096-person disposable ABI.
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -Icore tools/persistent_world.cpp -o /usr/local/bin/persistent-world
RUN mkdir /tmp/persistent-smoke && persistent-world create /tmp/persistent-smoke 123456781234423482341234567890ab 42 && persistent-world run /tmp/persistent-smoke 123456781234423482341234567890ab 120 60 && persistent-world run /tmp/persistent-smoke 123456781234423482341234567890ab 240 60 && persistent-world status /tmp/persistent-smoke 123456781234423482341234567890ab && rm -r /tmp/persistent-smoke
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-scarcity
RUN lab-world-scarcity 42 43200 60 >/tmp/scarcity.csv && rm /tmp/scarcity.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-triage
RUN lab-world-triage 42 43200 60 >/tmp/triage.csv && rm /tmp/triage.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-age-nutrition
RUN lab-world-age-nutrition 42 43200 60 >/tmp/age-nutrition.csv && rm /tmp/age-nutrition.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-resource-memory
RUN lab-world-resource-memory 42 43200 60 >/tmp/resource-memory.csv && rm /tmp/resource-memory.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_PORTABLE_SUPPLIES_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-portable
RUN lab-world-portable 42 43200 60 >/tmp/portable.csv && rm /tmp/portable.csv
# Matched calibrated civilization rules, identical capacities and ecology.
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-calibrated
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-proactive
RUN lab-world-calibrated 42 43200 60 >/tmp/calibrated.csv && lab-world-proactive 42 43200 60 >/tmp/proactive.csv && rm /tmp/calibrated.csv /tmp/proactive.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_SETTLED_FOUNDER_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-settled
RUN lab-world-settled 42 43200 60 >/tmp/settled.csv && rm /tmp/settled.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_SETTLED_FOUNDER_PROBE -DPG_DAILY_SUBSISTENCE_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-daily
RUN lab-world-daily 42 43200 60 >/tmp/daily.csv && rm /tmp/daily.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-family
RUN lab-world-family 42 43200 60 >/tmp/family.csv && rm /tmp/family.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_INHERITED_ENDURANCE_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-endurance
RUN lab-world-endurance 42 43200 60 >/tmp/endurance.csv && rm /tmp/endurance.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_INHERITED_PERCEPTION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-perception
RUN lab-world-perception 42 43200 60 >/tmp/perception.csv && rm /tmp/perception.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_DEPRIVATION_CLOCK_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-deprivation
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_DEPRIVATION_CLOCK_PROBE -DPG_INHERITED_CONSTITUTION_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-constitution
RUN lab-world-deprivation 42 43200 60 >/tmp/deprivation.csv && lab-world-constitution 42 43200 60 >/tmp/constitution.csv && rm /tmp/deprivation.csv /tmp/constitution.csv
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_PORTABLE_SUPPLIES_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-family-carry
RUN g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -fwrapv -ffp-contract=off -DPG_DISPOSABLE_SCALE_PROBE -DPG_DISPOSABLE_4096_PROBE -DPG_INFANT_CARE_PROBE -DPG_SHELTER_CONDITION_PROBE -DPG_BUILDING_UPKEEP_PROBE -DPG_HOUSING_OCCUPANCY_PROBE -DPG_STONE_TOOL_BENEFIT_PROBE -DPG_REALISTIC_GESTATION_PROBE -DPG_SCARCITY_EXPLORATION_PROBE -DPG_CARE_TRIAGE_PROBE -DPG_AGE_NUTRITION_PROBE -DPG_RESOURCE_MEMORY_PROBE -DPG_FAMILY_PROVISIONING_PROBE -DPG_PORTABLE_SUPPLIES_PROBE -DPG_INHERITED_STRENGTH_PROBE -Icore tools/lab_world.cpp -o /usr/local/bin/lab-world-strength
RUN lab-world-family-carry 42 43200 60 >/tmp/family-carry.csv && lab-world-strength 42 43200 60 >/tmp/strength.csv && rm /tmp/family-carry.csv /tmp/strength.csv
ARG SOURCE_REV=unknown
RUN printf '%s\n' "$SOURCE_REV" > /opt/lab-source-revision
COPY lab/run.py /opt/lab-run.py
ENV PYTHONDONTWRITEBYTECODE=1 PYTHONUNBUFFERED=1
USER 65534:65534
ENTRYPOINT ["python3","/opt/lab-run.py"]
