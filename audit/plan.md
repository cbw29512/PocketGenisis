# PocketGenesis: consolidated architecture and remediation plan

Repo: `cbw29512/PocketGenisis`, branch `experiment/natural-balance-lab` @ `9db43283d510a1265550cf00df649ed9dd08d238`. Review date 2026-11-30. This plan is **read-only with respect to the repo**: nothing in `core/`, `tests/`, `docs/` or `benchmarks/` was modified. Companion files: `traceability_matrix.csv` (176 rows), `mechanic_dispositions.csv` (93 macros), `schema/`, `tick_architecture.md`, `p0_repro/`, `calibration.md`, `elecrow_budgets.md`, `checklist.md`, `evidence/`.

## 0. Executive summary
- The repository already contains most of the parts of the vision, but they are **fragmented across ~94 compile-time macros and ~58 lab profiles**. The only **persistable** world (default profile D, rules 1) leaves out most of the realistic mechanics. The richest profile, the 53-flag genesis trial, is RAM-only (`#error` on checkpoint; P0-6).
- **Eight P0 defects block production.** All 8 reproduce at HEAD as 10 runnable harnesses (`p0_repro/run_all.sh` exits 10). Four of them are *artificial caps or biases* that contradict the owner's "no steering" rules:
  - P0-1: a world-wide birth ceiling of one pair per 600 ticks.
  - P0-2: a lifetime-births cap from slot-bound IDs and the archive.
  - P0-4: knowledge is founders-only, so mortals can never research or build.
  - P0-5: a deterministic, pre-rolled death age of 60–80.
- The other four are integrity defects:
  - P0-3: the device seed is fixed at 42/43.
  - P0-6: the trial profile is not persistable.
  - P0-7: an unvalidated biome in a restored checkpoint leads to out-of-bounds reads and UB.
  - P0-8: a new finding. Rules identity is not recorded, so a world saved under one rule set loads silently under another.
- Calibration shows the default physiology kills in **~1.7 days without food or water**, versus 45–70 days and 3–6 days in reality. That single fact explains 99.6% deprivation deaths and the 50.5% under-2 mortality in default runs. The repo already contains the fix (the deprivation clock, trial-only). **Most fixes are adoptions, not inventions.**
- Recommended path: **consolidate, don't rebuild.**
  1. Freeze the current behaviour as executable legacy rules.
  2. Harden the load boundary.
  3. Move to a sectioned v2 codec with a Rules Manifest.
  4. Turn macros into data.
  5. Fix the four steering caps by replacing them with per-individual natural mechanisms.
  6. Integrate the qualified lab mechanics.
  7. Qualify on the device.

## 1. Guiding constraints (from the owner)
- An autonomous civilization driven by natural conditions, entropy, chaos and individual decisions.
- No population targets, scripted advancement, guaranteed survival or artificial ecological balance (MVP.md:76; FULL_PROJECT_HANDOFF.md §2 and :20).
- Lifespan figures are calibration targets, **not caps**. Acceleration changes speed only.
- Every fix in this plan **removes** a cap or bias, or replaces an abstract rule with a mechanistic one. None adds a corrective force. Population-level numbers appear only as *validation bands* that are reported, never fed back.

## 2. Ordered phases (dependency order)
Status vocabulary follows the handoff (§6): Not implemented / Partial / Implemented unverified / Verified / Blocked.

| Step | Name | Prerequisites | Main files touched | Safety net (must pass before merge) | Rollback |
|---|---|---|---|---|---|
| **S0** | Safety net | none | `tests/` (new), `.github/workflows/` (new), `audit/p0_repro` promoted to `tests/regression/` as expected-fail | (a) Golden digests: for seeds {1,2,5,9,10,11,21,31,51} × profiles {D, B, NB}, record `fnv1a(checkpoint)` every 4,320 ticks for 10 sim-years. (b) The full existing test suite (phase 1: all PASS). (c) The P0 harnesses, marked XFAIL. (d) UBSan/ASan build of the persistent world | CI-only; revert the workflow commit |
| **S1** | Load-boundary hardening + entropy seed | S0 | `core/integrated_world.hpp` `valid()`; `storage/checkpoint_codec.hpp`; `core/terrain_renewal.hpp:42,77`; `benchmarks/elecrow/src/integrated_sd.cpp:178`, `genesis_trial.cpp:61` | P0-7 and P0-7b flip to PASS. A 100k-case mutation fuzz (`p0_07b`) gives 0 UB. Golden digests are unchanged (validation only). P0-3 passes with an `esp_random()`-derived requested seed plus a recorded accepted seed | Revert the commit. Saves are unaffected (no format change) |
| **S2** | Codec v2 (PGW2) + Rules Manifest + event log | S1 | new `storage/pgw2_codec.hpp`, `core/rules_manifest.hpp`; `storage/fat_identified_slots.hpp` (magic dispatch) | Round-trip of every v1 fixture through v1 → v2 → canonical digest equality. P0-8 passes: a mismatched `rules_id`/`feature_bits`/`params_digest` is refused. Power-cut simulation on the host slot store. JSON export validates against `schema/pocketgenesis_world_v2.schema.json` | The v1 reader and writer stay. A feature flag selects the writer, and the default stays v1 until the owner approves |
| **S3** | Profile collapse: macros become data | S2 | all `#ifdef PG_*` in `core/` (93 macros; see `mechanic_dispositions.csv`); `lab/run.py`; `platformio.ini` | For each legacy profile (D, B, T, NB and the 58 lab profiles), the manifest-driven binary must reproduce the macro-built binary's golden digest **bit-exactly**. P0-6 passes: trial worlds persist | Keep the macro builds as reference until all digests match; revert per subsystem |
| **S4** | Identity/history decoupling | S2, S3 | `core/world.hpp` (Citizen id u64, next_id), `core/lifecycle.hpp:35-97`, `storage/history_segment.hpp`, `integrated_archive_retirement.hpp` | P0-2 passes (a pair with 502+ archived deaths still conceives). A 1,000-year host run with history spilled to disk shows no capacity_stop (the D2 run stopped at 224 y). Legacy rules digests are unchanged | v2 rules only. Legacy rules ids keep v1 behaviour |
| **S5** | Demography v2 | S4 | `core/lifecycle.hpp`, `mortality.hpp`, `senescence.hpp`, `natural_balance_mortality.hpp`, `deprivation.hpp`, `care.hpp`, `simulation.hpp` (ordering), `age_fertility.hpp` | P0-1, P0-5 pass. The fairness test passes: with the per-tick permutation, a slot-0 vs slot-N survival advantage is not significant (χ² p > 0.05 over 32 seeds). Validation bands per calibration.md §2 are **reported** (not gated) on 32 seeds × 500 y | New `rules_id` (100). Old worlds stay on the legacy rules unless the owner migrates them |
| **S6** | Knowledge and work v2 | S5 | `discovery.hpp`, `construction.hpp`, `multi_field.hpp`, `skill_book.hpp`, `skill_lesson.hpp`, `career_policy.hpp`, `labor_demand.hpp`, `utility_ai.hpp`, `knowledge_continuity.hpp`, `relationship*.hpp` | P0-4 passes (a mortal researches and builds after the founders are incapacitated). Research outcome distribution is invariant to the cadence (60 vs 43,200) via the KS test (C12). Knowledge-loss test: when a single holder dies untaught, the technique is lost | rules_id 101; revert per module |
| **S7** | Ecology v2 | S3 (can run in parallel with S5/S6) | `wildlife*.hpp`, `terrain_renewal.hpp`, `freshwater.hpp`, `ecology.hpp`, `exceptional_fall.hpp`, `predator_encounter.hpp`, `wildlife_encounter.hpp` | Nature-only control arm (no Pixels) over 32 seeds × 500 y: herbivore extinction fraction, CV and irruption–crash statistics are reported. Conservation ledgers balance exactly. Human food ≠ wildlife forage (D10) | rules_id 102 |
| **S8** | Device | S2 (codec), S5–S7 for the final soak | `benchmarks/elecrow/src/integrated_sd.cpp` (SPI clock, async save task), `storage/fat_identified_slots.hpp` | checklist D-1…D-8: save ≤ 1 s or non-blocking; 200 power cuts recover; host/device digest equality; 72 h soak | Keep the pinned known-good firmware (b61ae7b / 866ec02) and the owner card untouched |
| **S9** | Release qualification | all | docs, CHANGELOG | All rows of `checklist.md` | — |

**Critical path:** S0 → S1 → S2 → S3 → S4 → S5 → S6 → S8 → S9. S7 runs in parallel after S3.

**The owner's existing device world (Year 9, generation 533):** it must never be migrated automatically. Under S2/S3 it keeps running as legacy `rules_id 1` with the exact v1 codec. Any migration to v2 rules is a separate, owner-approved, copy-first operation (schema §7).

## 3. Unified schema and tick architecture
These are specified in `schema/schema.md`, `schema/pocketgenesis_world_v2.schema.json` (validated as JSON Schema 2020-12) and `tick_architecture.md`. Key decisions:
- **One binary** with the Rules Manifest stored in every save.
- Integer and fixed-point only in authoritative state.
- **Keyed counter-based RNG** for all new mechanics, so toggling a mechanic never shifts other draws.
- A double-buffered decide-then-resolve tick with a per-tick fair permutation.
- Biological-time cadences.
- Monotone u64 IDs with history on SD.
- Explicit field validation on load, including biome == classify(elevation, moisture) and the terrain fingerprint.

## 4. Integrating the experimental mechanics into ONE persistable engine
### 4.1 Qualification criteria (all must hold to ADOPT)
1. **Mechanistic and local.** It acts through an individual's or a tile's actual state, never through a global population, a target or a quota.
2. **No steering.** Removing it must not need a compensating force, and adding it must not "guarantee" an outcome.
3. **Deterministic.** Integer, using a keyed RNG domain, and order-independent.
4. **Persistable.** Every field it introduces is in the schema with range and validation. It round-trips and has a migration rule.
5. **Tested.** It has unit tests (it exists in `tests/` at HEAD, or one is added) plus inclusion in the golden-digest set.
6. **Calibrated or calibratable.** Its parameters map to a cited quantity (calibration.md) or are explicitly marked provisional.
7. **Budgeted.** Its RAM and time cost fit the Elecrow budget at 4,096 resident Pixels (elecrow_budgets.md).
8. **Owner-consistent.** It does not contradict an approved owner requirement (traceability_matrix OWN-*).

**ADAPT** means it passes 1–2 but the shape or parameters need change. **DEFER** means it needs an owner decision or depends on unbuilt infrastructure. **RETIRE** means it is dead code, a duplicate, or an observer-only flag (moved to the non-authoritative observation section).

### 4.2 Disposition summary (`mechanic_dispositions.csv` has all 93 macros with reasons)
| Disposition | Count | Highlights |
|---|---|---|
| ADOPT | 52 | DEPRIVATION_CLOCK, REALISTIC_GESTATION, ROOTED_FORAGE, WILDLIFE_CONDITION, the INHERITED_* traits, RPG_BIRTH_ROLL, MORTAL_APTITUDE/FARMING, RESOURCE_MEMORY, PORTABLE_SUPPLIES, CARE_TRIAGE, FAMILY_PROVISIONING, UTILITY_AI, AGE_FERTILITY, the wildlife ESCAPE/ENCOUNTER/PREY_SWITCH/PARTIAL_RATION, WINTER_FORAGE, EXCEPTIONAL_FALL |
| ADAPT | 14 | NATURAL_BALANCE (keep the machinery, retire the median-45 table), ANNUAL_SENESCENCE (smooth Gompertz, no 120 cliff), REPRODUCTIVE_DRIVE (behaviour, not the hazard), WILDLIFE_BREEDING (condition-dependent), BUILDING_UPKEEP (any qualified Pixel), STONE_TOOL_BENEFIT (actual tools), DAILY_SUBSISTENCE/AGE_NUTRITION (energy balance), RESERVE_GOAL, FARM_APPRENTICE, SKILLS, MULTI_FIELD, RPG_AGING, WILDLIFE_TOLERANCE |
| DEFER | 3 | LUSH_FOUNDING (a founding-site selection bias, which is an owner decision), SETTLED_FOUNDER (founder role), ADVANCED_GEOLOGY (needs dynamic sites) |
| RETIRE | 20 (+3 to observer) | 8 dead env flags with 0 code uses (CONSTRUCTION, COOKING, DISCOVERY, FAMILY, SETTLEMENT, SHELTER, STORAGE, WILDLIFE), 9 unused *_V1 tokens, DISPOSABLE_SCALE/4096 (become `capacity_class`), ELECROW_GENESIS_TRIAL (becomes a manifest); evidence flags move to the observer |

The 20 headers that no runtime includes (age_fertility, career_policy, copper_work, exceptional_fall, knowledge_continuity, labor_demand, mining_work, ore_demand, ore_logistics, pixel_aptitude, pixel_profile, predator_encounter, relationship_kinship, relationships, settled_founder, skill_book, skill_lesson, utility_ai, wildlife_encounter, and admission_headroom, which is tools-only) are integrated in S5–S7 per the table. Their existing tests are the starting safety net (`evidence/tests_by_header.txt`).

### 4.3 Integration mechanics
- Each adopted macro becomes a `feature_bits` bit with a `params` table entry (schema §8). Code changes from `#ifdef PG_X` to `if (rules.has(X))`, evaluated once per phase. This is not per entity, so the cost is negligible.
- Order of conversion: leaf mechanics first (no dependents), then the 17 `#error` dependency guards become manifest validation rules (e.g. FAMILY_PROVISIONING requires INFANT_CARE and CARE_TRIAGE: `care.hpp:9`).
- Each conversion PR must reproduce the macro-built golden digest for every profile that used the macro (S3 safety net).

## 5. P0 defects: repro and regression status
See `p0_repro/README.md` (exact inputs, commands, expected and actual results). `bash p0_repro/run_all.sh /path/to/repo` exits with the number of failing checks: **10 at 9db4328** (all reproduce). P0-7 was fix-validated against a scratch patch (biome == classify check in `valid()`): p0_07 and p0_07b PASS with no UBSan report (`evidence/p0_fix_validation_biome.log`).

| P0 | Defect | Harness | At 9db4328 | Fixed in |
|---|---|---|---|---|
| 1 | World-wide birth ceiling (one pair per 600 ticks) | p0_01_birth_ceiling.cpp | FAIL: 50 pairs give 34 births/yr, 1,000 pairs give 10/yr | S5 |
| 2 | Lifetime births capped by slot/archive | p0_02_lifetime_cap.cpp | FAIL: 0 conceptions with 502 archived | S4 |
| 3 | Fixed device seed 42/43 | p0_03_fixed_device_seed.py | FAIL | S1 |
| 4 | Founders-only knowledge | p0_04_founders_only_knowledge.cpp | FAIL: 0 mortal research or builds | S6 |
| 5 | Pre-rolled deterministic lifespan | p0_05_prerolled_lifespan.cpp | FAIL: age 70 dies 1000/1000, 71 never | S5 |
| 6 | Trial profile not persistable | p0_06_trial_profile_not_persistable.sh | FAIL: 34 `#error` guards | S3 |
| 7 | Restored biome unvalidated → OOB (terrain_renewal.hpp:42/77) | p0_07 + p0_07b fuzz | FAIL: UBSan | S1 (validated) |
| 8 | Rules identity not recorded | p0_08_rules_identity.cpp/.sh | FAIL: cross-loads accepted | S2 |

## 6. Overlooked requirements and failure scenarios
| # | Scenario or requirement | Current state (verified) | Mitigation (step) |
|---|---|---|---|
| F1 | Rule changes between firmware builds silently reinterpret an existing world | P0-8 | Rules Manifest (S2) |
| F2 | Power cut during a save | Alternate-slot write with readback; not physically tested (INTEGRATED_SD_EVIDENCE "interrupted-write recovery remain open") | 200-cut rig (S8) |
| F3 | SD card full | Not handled explicitly | Pause saves visibly; never overwrite history (S8) |
| F4 | SD card removed or failed mid-run | Save fault latches (`autosave_clock`) | UI alert; keep simulating in RAM, flagged non-durable (owner decision) |
| F5 | Blocking 3.3 s saves stall UI and sim | Measured | Async/incremental save, faster SPI (S8) |
| F6 | History exhaustion halts births after ~224 y | Measured (d2 run) | S4 |
| F7 | Host/device float divergence in terrain generation | `terrain_probe.hpp:24,38-39` uses float noise | Integer noise or a per-seed fingerprint CI (S2/S8) |
| F8 | Single-holder knowledge never lost, so no Tasmanian effect is possible (Henrich 2004) | Only 2 founders hold it | Per-Pixel knowledge (S6) |
| F9 | Global wildlife extinction in 7/32 device runs (4 by year 2, 3 at years 130–205) | Measured in phase 1 | Rooted forage + condition breeding (S7) |
| F10 | Seed admission biases the founding site | `world_admission.hpp` minima; `LUSH_FOUNDING` stronger | Owner to confirm the admission minima are acceptable "diversity" rules |
| F11 | Fairness: slot order and founders-first give a systematic advantage | `simulation.hpp` order | Per-tick permutation (S5) |
| F12 | Acceleration changes outcomes (research cadence) | C12 | Biological-time cadences (S6) |
| F13 | Owner test world must survive every upgrade | No v1 fixture of a mature world in CI | Copy the owner card image (read-only) into a private fixture; CI round-trip (S2) |
| F14 | Long runs reach u16 counters (tile stocks, wildlife counts) | Saturating in places | Range audit plus a saturation test per field (S2 schema validation) |
| F15 | No RTC, so UTC metadata is wrong | Not authoritative | Keep it as metadata only |
| F16 | The observer reads mid-tick state | Observer is a separate path | Snapshot at the tick boundary (S8) |

**Suggestions true to the vision (all mechanistic, none steering):**
- Seasonal migration of herds and people following forage.
- Oral tradition and teaching as the only knowledge channel.
- Kin-based households and inheritance of tools and dwellings.
- Disease transmission by contact density (crowding as a natural cost of settlement).
- Natural disasters (floods from drainage, droughts from regional weather, fire in forest biomes).
- Soil exhaustion leading to abandonment and ruins.
- An immutable "chronicle" event log, so the owner can read the emergent history.
- A nature-only control world to compare against.

## 7. Owner decisions required
1. Approve this plan and the order of phases (S0–S9).
2. Legacy-rules policy for the existing device world: keep it on rules 1 forever, or migrate a copy.
3. The reproduction model: which partner gestates (gestational_parent) and the eligibility rules.
4. Whether founding-site admission minima (and LUSH_FOUNDING) are acceptable.
5. The founders' role (settled founder; do founders teach?).
6. Autosave policy: interval and acceptable data-loss window.
7. SD card class for multi-year runs.

## 8. What remains unverified
- Physical device tick cost (the 30–80× host factor is an estimate).
- Host/device digest equality.
- 4,096-scale performance: unmeasurable today because births never exceed ~500 living (P0-1).
- The owner test world's exact file layout. Its contents were not read; only the photo and serial evidence are in the repo.
- The 72 h soak, power-cut recovery and SD endurance (the model is an estimate).
- The full natural-balance suite at scale (phase 1 ran 7 seeds).
