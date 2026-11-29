# Pocket Genesis NucBox simulation laboratory

## Definition of done and boundaries
Use the shared authoritative integrated C++ tick, no rendering or delay, explicit seed and research cadence, separate experiment provenance and raw metrics, bounded concurrent processes, reproducible same-seed smoke, and visible failure/capacity stops. This first slice is not the full civilization qualification: no permanent archive integration, no resume, no enlarged geography, no guarantee of reaching a population target or any epoch. Keep Elecrow saves and existing services entirely separate.

## Experiment schema
Each unique run directory has manifest.json (schema version, exact source revision supplied at build, run ID, profile, seed range, ticks, cadence, dimensions, capacities, UTC start), one CSV and stderr log per seed, and outcomes.jsonl (seed, elapsed seconds, exit code, outcome). CSV snapshots at start, every 3600 ticks, completion or capacity stop. They include actual demographics, death causes, under-two mortality, age stages excluding immortal founders, food/water, wildlife/fish, discoveries, attempts and health. Founding admission may choose an accepted seed different from the requested seed. Never discard failed or capacity-limited worlds. Output is evidence, not a restorable world; interruption leaves partial evidence, never silently restarts an experiment.

## First run on NucBox
From an isolated clone of this repository at the reviewed lab revision, run:

    docker build -f lab/Dockerfile --build-arg SOURCE_REV="$(git rev-parse HEAD)" -t pocket-genesis-lab .
    mkdir -p "$HOME/pocket-genesis-lab/results"
    docker run --rm --network none --cpus=4 --memory=4g --memory-swap=4g --read-only --cap-drop ALL --security-opt no-new-privileges --user "$(id -u):$(id -g)" -v "$HOME/pocket-genesis-lab/results:/results" pocket-genesis-lab --smoke --seeds 2 --jobs 2

Then run a detached baseline experiment (no auto restart until durable resume is implemented):

    docker run -d --name pocket-genesis-lab-baseline --network none --cpus=4 --memory=4g --memory-swap=4g --read-only --cap-drop ALL --security-opt no-new-privileges --user "$(id -u):$(id -g)" -v "$HOME/pocket-genesis-lab/results:/results" pocket-genesis-lab --years 100 --seeds 32 --jobs 4 --cadence 60

    docker logs --tail 50 pocket-genesis-lab-baseline

A matched infant-care experiment uses --profile infant-care, same seeds and cadence. Run separately to keep the total CPU/RAM budget. The default cadence 60 matches the current observer test policy; normal research cadence 43200 is a separate experiment, never a speed multiplier. CPU throughput is unrestricted within the resource cap. No GPU, network at runtime, host ports or privileges.

Exit 0 means every requested seed reached its time horizon, not demographic or scientific certification. Exit 3 denotes at least one capacity stop; exit 1 denotes failures. Do not reuse or overwrite experiment directories.

## Remaining blockers in dependency order
1. Integrate the existing durable external history and genealogy with the integrated tick, eliminate artificial lifetime admission stops; make checkpoints and experiment resume transactional and revision-bound.
2. Measure actual throughput and peak RSS; remove fixed active-index and map limits via deterministic, tested regional structures rather than a global quota. Current lab 4096 descendants plus two founders, 8192 identities, 100x60 map; the profile is separate from device saves.
3. Compare paired infant-care and utility AI variants, including actual maturation, care opportunity, resource conservation, local movement and collapse/recovery; qualify combined rules before device activation.
4. Implement ordinary mortal learning/research and bounded technology catalogs with real prerequisites, work and material effects, then test paths through the approved epochs. No cosmetic unlocks, scripted progression or new physics for the lab.
5. Run multi-seed staged horizons, preserve unfavorable results and qualify the Elecrow separately (same rules, supported capacity, FAT32 recovery, hardware soak). No official founding or device flash from lab.

No NucBox deployment, runtime or hardware result is asserted until execution evidence exists.

## Geography and individual-Pixel experimental design (schema 2)
Add `--sites natural lowland grassland forest` to run a matched starting-location cohort for every requested seed. Map admission, accepted seed, initial resources, ecology, founder personalities, and initial RNG states are unchanged within each cohort; only the two founder starting positions change. Alternative sites use a separate deterministic reservoir RNG and must meet existing admission suitability. Missing sites report site_unavailable (exit 4 if no failures/capacity stops); never regenerate the map to force a match. Drylands and highlands remain part of natural geography but are not forced starts under the current production safety policy. River/lake proximity, coastline, island isolation, mountain access and geology interventions require additional qualified treatments; do not mislabel lowlands as rivers.

Each treatment has its own aggregate CSV and log, plus .land.csv (all initial tiles, terrain, moisture, resource stocks, ore and founder start), .pixels.csv (stable identity, parents, guardian, birth tick, location, biome, needs, traits, role, action, death cause), and .events.csv (actual research event, technology ID and responsible Pixel ID). Every recorded living birth and death is captured, with periodic living snapshots every 3600 ticks. Fatal births appear as death records with birth tick. The sample cadence does not log every action; individual lifetime summaries and causal learning/work attribution are future improvements. Current research remains founder-only; do not infer that a mortal contributed to a discovery. Compare actual trajectories and uncertainty across many matched seeds rather than claiming a single run proves causation. These extra files can grow substantially; measure disk use before expanding cohorts.

CI verifies identical geography and initial resource rows, matching founder traits, and an admitted grassland treatment. Runtime deployment and multi-generation evidence still pending.

## Infrastructure condition and actual delivered services
The lab now writes .services.csv with cumulative real cooking meals/fuel/relief, shelter recovery, food reserve deposits/withdrawals/spoilage/care, crop harvests/food/water/distribution, irrigation transfer, managed animals/meat/fodder and manure application, alongside completed site counts. Zero usage is valid, not an automatic benefit. Compare resource costs and outcomes in matched cohorts; the file is observer-only.

core/infrastructure_condition.hpp is a tested-by-regression candidate (CI pending): a completed site's condition starts at 100, loses one point per elapsed simulated month (provisional), and scales nominal service capacity by condition. Paid local repairs require a qualified, healthy/available actual founder, one wood and one stone, and a reserved discretionary action; restore up to ten points, cannot duplicate within a site/tick, and do not resurrect a ruin. A zero-condition site retains its identity but offers zero candidate service. This is not yet wired into actual construction, service delivery, scheduler, or checkpoint encoding; those are mandatory next steps. Do not report actual deterioration, repair scheduling or collapse effects until integrated. Do not charge one worker multiple jobs in a tick; explicitly reconcile farm/store/pen contents and wildlife land use before disabling structures. Do not activate on existing Elecrow saves without rule/version and migration tests.

## Accuracy-first decision and shelter-service experiment
Owner approves reducing supported active population rather than removing causal mechanics; hardware upgrades are acceptable after measured bottlenecks. 4096 remains a comparative benchmark, not a release requirement or biological cap. Retain complete per-Pixel and world histories and measure actual speed, memory, storage and rule fidelity. A hardware admission stop must be visible and never masquerade as mortality or natural infertility. No new hardware purchase authorized.

The opt-in `--profile shelter-wear` candidate now ages completed huts in the authoritative integrated tick and limits the real shelter recovery service. Fractional slot capacity is distributed over 100 ticks without RNG; at 75% condition a nominal two-slot hut offers 150 slot opportunities per 100 ticks, not guaranteed healing. Baseline and infant-care binaries remain unchanged. Condition fields have an experimental PGCI version 2 codec; no automatic migration or production activation. Tests cover no unavailable service, fractional throughput and checkpoint/reload replay. Condition wear is deliberately provisional and not yet weather/material differentiated. Repair primitive exists but no actual maintenance work scheduler is connected, so this profile is a controlled neglect experiment, not a realistic finished economy. Other building effects, housing occupancy, ruin rebuilding and mixed-profile experiments remain pending. Docker lab itself still lacks durable resume. Latest exact CI pending.

## First mortal aptitude experiment
Run with `--profile mortal-aptitude`. The six potential stats are deterministic 3d6 values derived from accepted world seed and immutable mortal ID, with no founder stats, no extra world RNG consumption and blank founder CSV fields. This first profile uses independent birth potential for all mortals, not yet genetic inheritance. At actual adult maturation the existing three purpose labels are selected using personality and aptitude weighted preferences with an independent deterministic draw. No new job execution, skill training, attribute-dependent hunting or research yet. Initial purpose is not a career restriction. Existing device and other profiles are unchanged. Checkpoint compilation for this profile is explicitly refused until a versioned persistent design is qualified. First run one year, four seeds, natural/lowland/grassland/forest, then inspect evidence and actual throughput before longer trials. Missing sites/capacity stops remain visible. Tests include a controlled birth and independent maturation fixture, not evidence of actual long-term survival. CI pending; deployment not verified.
