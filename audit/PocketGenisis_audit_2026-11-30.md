# PocketGenisis Independent Audit — experiment/natural-balance-lab

Audit date: Mon Nov 30, 2026 (ET). Read-only. Nothing was pushed, committed, or opened on the remote.
Revision audited: `9db43283d510a1265550cf00df649ed9dd08d238` (HEAD of `experiment/natural-balance-lab`, 21:38 ET), 1,081 commits, 463 tracked files. The handoff's source anchor `6fbcfe4` is an ancestor of this revision.
Scratch work (test runner, sims, fuzz harness, outputs): `/workspace/audits/pg_scratch/`. Clone: `/workspace/audits/PocketGenisis` (working tree left clean).

Legend for "how verified": **R** = I ran it this session; **C** = verified by reading code (not executed); **D** = documentation only / owner evidence in repo, not reproduced.

---

## 1. Executive summary

**Overall verdict: NOT production-ready. NOT ready for official Genesis. Review-ready as a well-tested *research prototype*; private beta only on a disposable world, and only after the P0 items below.**

| Readiness | Verdict |
|---|---|
| Review readiness | Yes — code is clean, strict-compiled, sanitizer-clean, extensively self-documented, and the handoff is honest that it is a "development candidate". |
| Private (disposable) beta | Not yet — the persistable device profile hits a hard lifetime cap and every device boots the same seed. |
| Release / official Genesis | No — 82/82 MVP boxes open; 6 of 8 acceptance gates partial, 2 missing; no 72 h soak; no migration; Observatory relay/dashboard absent. |

What is genuinely strong (verified):
- **Determinism**: same seed → byte-identical metrics across runs, `-O0` vs `-O2`, and with/without `-fwrapv -ffp-contract=off` on host (R). Save/reload over **4,322 checkpoint cycles (60 sim-years)** matched a continuous run exactly (R).
- **Test suite**: **161/161 host test programs pass** under `-std=c++17 -Wall -Wextra -Werror -pedantic -fsanitize=undefined` (R); 7 integrated/storage tests also pass under ASan+UBSan (R); Python lab tests pass when run the CI way (R).
- **Persistence discipline (host)**: A/B slots, CRC32, fsync + readback + atomic rename + dir fsync; torn/corrupt slot falls back to the other slot in read-only mode; both-corrupt refuses with no silent new world (R).
- **Hard honesty in code**: experimental features are compile-time-fenced from the save format with `#error` guards (storage/integrated_checkpoint.hpp:1-70) — no silent field loss.

What blocks the vision (verified):
1. **Births are a world-wide lottery with a fixed ceiling.** One conception opportunity per 600 ticks for the *whole planet* (core/lifecycle.hpp:36), choosing one pair (lifecycle.hpp:66-75) with ≤45% success (core/reproductive_drive.hpp:46-51) ⇒ **max ≈32 births/simulated year regardless of population**. In 4096-capacity runs every thriving world converged to **~21 births/yr at 334–426 living** — population is set by a code constant, not by ecology or individual choice (R).
2. **Lifetime population cap on the device.** Default/persistable profile holds 512 lifetime records (core/world.hpp:136); conception stops when living+dead+pregnant reaches 512 (lifecycle.hpp:43). Archive retirement exists only in host tools; **the Elecrow firmware never retires history** (no `retire`/`segment` in benchmarks/elecrow). **32/32 seeds hit `capacity_stop` (median 224 sim-years; earliest 44 years)** (R). After that the world can only decline to the two founders, permanently.
3. **Every device creates the same world.** `sim->create(42)` (benchmarks/elecrow/src/integrated_sd.cpp:178) and `create(43)` (src/genesis_trial.cpp:61). Entropy is used only for the UUID. This defeats the project's central principle ("same laws, different seeds").
4. **Only the two founders can research, know technology, or build.** `discovery::State::known` is `std::array<Mask,2>` (core/discovery.hpp:63); construction owners are founders only (core/construction.hpp:184,193,218). Mortal Pixels can never invent, learn or lose technology ⇒ knowledge loss/regression (PX-31/47) is impossible; all 9 runtime techs are found by year 14–24 (normal cadence) and then progress stops forever (R).
5. **Mortality is deprivation-only and lifespan is pre-rolled.** Default death is deterministic at a birth-rolled age of 60–80 (world.hpp:119, lifecycle.hpp:137, mortality.hpp:44), contradicting "no fixed maximum age". Across 32 device-profile worlds: **99.6% of deaths starvation/dehydration, 50.5% under age 2, 0.0% old age, 0.1% disease** (R).

---

## 2. What I ran (evidence)

| Item | Command / harness | Result |
|---|---|---|
| Host suite | Parallel replica of `scripts/test-host.sh` flags (`pg_scratch/run_tests.sh`) | **161/161 PASS**, build 175 s CPU, run 62 s CPU; tree clean after |
| ASan+UBSan | integrated_world, integrated_checkpoint, integrated_recovery, host_integrated_archive, archive_cycle, civilization_beta, lifecycle tests | 7/7 PASS |
| Python lab tests | `python3 -m unittest discover -s lab -p <test>` for all 7 + `tools/test_elecrow_balance_csv.py` | All OK. NOTE: 5 fail with `python3 -m unittest lab.<module>` (import-path dependent). |
| Catalog | `lab/validate_technology_catalog.py` | 147 nodes, depth 15, **runtime_enabled: 0** |
| Determinism | seed 7, 20 yrs ×2; `-O0` vs `-O2`; no fp flags | Identical |
| Save/reload | `persistent-world` seed 2 → 60 yrs (4,322 generations) vs continuous `lab-world` | Identical living/births/deaths at tick 2,592,000 |
| Power-loss / corruption | truncate slot A; flip a byte in slot B; truncate both; delete history segment | A/B fallback (read-only); both-bad → refuse; missing segment → refuse |
| Fuzz (CRC-fixed mutation, 3,000 cases, ASan/UBSan) | `pg_scratch/fuzz.cpp` | 118 accepted, 2,882 rejected, **UBSan OOB read at core/terrain_renewal.hpp:42/77/94/99** from unvalidated `biome` |
| Long-horizon sims | 32 seeds × 500 yr device profile (254/512); 12 seeds × 300 yr 4096 profile; 8 seeds × 300 yr device profile at normal research cadence 43200; natural-balance lab profile, 4096 cap, 300 yr target (7 seeds, partial; stopped at report time) | See §6 |
| Checkpoint size | integrated checkpoint | **248–254 KB** per save |
| CI | `gh run list` / `gh run view` | Host core ✅, NucBox lab ✅ and Elecrow observer build ✅ (run 46562657005) on 9db4328 |

---

## 3. Requirements traceability

Sources: docs/MVP.md (601 lines; 82 unchecked boxes = PX-01..56, OBS-01..06, BLD-01..07, LONG-03 (MVP.md:235), 7 resource-economy gates L284-302, 5 workforce gates L579-593) plus 8 numbered acceptance gates (MVP.md:8-16) and the divergence release gate (MVP.md:26-31). Docs claim none are closed; I agree — **0 are fully implemented-and-verified at release grade.** "Verified" below means the mechanic exists in a runtime profile and I observed it working; it does not mean the gate's full acceptance criteria are met.

Runtime profiles checked: **D** = default persistable integrated profile (core/integrated_profile.hpp), **T** = Elecrow genesis-trial (platformio.ini:187-256, RAM-only). Headers in *no* runtime profile: career_policy, labor_demand, mining_work, ore_logistics, ore_demand, copper_work, relationships, relationship_kinship, utility_ai, skill_book, skill_lesson, knowledge_continuity, predator_encounter, wildlife_encounter, natural_balance_mortality, pixel_aptitude, pixel_profile, exceptional_fall, settled_founder, age_fertility (R: `g++ -MM`).

### 3.1 Acceptance gates (MVP.md:8-16) and divergence gate

| ID | Requirement | Status | Evidence | How |
|---|---|---|---|---|
| G1 | Exactly two founders; restore same world/RNG/history after reboot; invalid save never creates a world | Partial | Host verified (storage/checkpoint.hpp:49-66; persistent_world.cpp). Device: 9 saves short-run (INTEGRATED_SD_EVIDENCE.md); device seeds hard-coded (integrated_sd.cpp:178) | R (host), D (device) |
| G2 | Seeded host tests: gathering, shelter, fire, birth, roles, death, learning, **knowledge loss**, founder recovery, collapse recovery | Partial | 161 tests pass; knowledge loss impossible (discovery.hpp:63 founders-only); roles = personality argmax (world.hpp:153-158) | R/C |
| G3 | Seasons affect growth/water/work/health; no negative balances; renewables recover; no founder deadlock | Partial | Seasonal renewal (terrain_renewal.hpp:39-99); founders survived all runs; no exposure/cold death cause (world.hpp:140) | R/C |
| G4 | Display animates; touch inspection without pausing | Partial | benchmarks/elecrow/observer_*.hpp compile in CI; no physical evidence reproduced | C/D |
| G5 | Portable export/import; recover corrupt checkpoint/log; cross-device restore | Partial | Endian-explicit codec (storage/byte_codec.hpp); no export/import tool; no cross-device test; no migration (integrated_checkpoint.hpp:121-123) | R/C |
| G6 | Deterministic replay + 5 real-years-equivalent accelerated run with invariants | Partial | Replay verified (R); 5 real years ≈ 3,650 sim-years impossible on device profile (cap at 44–250 yrs); lab horizon capped 10,000 yrs (tools/lab_horizon.hpp:7) | R |
| G7 | 72 h device soak, memory/latency/fps/temp/power-cut | Missing | No soak evidence; genesis trial RAM-only | D |
| G8 | Update/recovery without replacing world; firmware backup | Missing | maintenance/host_reset.hpp host prototype only; USB maintenance adapter absent | C |
| LONG-03 | Standalone Elecrow first: continuous multi-year service, recoverable history (MVP.md:235) | Partial | Device saves/restores (D); but lifetime cap with no device retirement (D2) and 3.3 s blocking saves (D12) prevent multi-year service | R/C |
| DIV | Same seed identical; ≥32 seeds diverge meaningfully; perturbation tests | Partial | Same-seed verified (R). My 32-seed suite: outcomes are **bimodal and constant-driven**, not divergent (§6). No agreed thresholds. Device uses fixed seed. | R |

### 3.2 PX requirements (MVP.md:108-263)

| ID | Short title | Status | Evidence (file:line) | How |
|---|---|---|---|---|
| PX-01 | Pixel identity, stable IDs, genealogy | Partial | population.hpp:100-160 (ID index + genealogy); UI terminology unverified | C |
| PX-02 | Hunger/thirst, real local debits | Implemented & verified | survival.hpp:62-90; starvation/dehydration deaths in all runs | R |
| PX-03 | Fatigue, sleep, rest | Partial | fatigue.hpp in D (integrated_profile.hpp:14); no day/night sleep cycle | C |
| PX-04 | Reproductive drive | Partial | reproductive_drive.hpp:46-55 in D; but global single-pair lottery (lifecycle.hpp:36-97) | R/C |
| PX-05 | Social/safety/curiosity/comfort/ambition needs | Documented, not implemented | utility_ai.hpp not in any runtime; personality only gates wander (survival.hpp:194) and research odds (discovery.hpp:79) | C |
| PX-06 | Contextual action selection | Partial | Fixed priority cascade survival.hpp:62-200 | C |
| PX-07 | Low-population feedback | Partial | reproductive_drive advance (lifecycle.hpp:38) | C |
| PX-08 | Crowding feedback | Partial | crowding.hpp in D/T; effect not observed in runs | C |
| PX-09 | Environmental/event feedback | Partial | weather → renewal only; no exposure, disaster, predator injury in runtime | C |
| PX-10 | Differentiated finite resources/exploration | Partial | terrain_probe/terrain_resources/world_admission in D | C |
| PX-11 | Gathering & hunting | Partial | Gathering yes; human-edible food and wildlife forage are the same `Tile::food` pool (world.hpp:18-20) | R/C |
| PX-12 | Balanced wildlife | Partial – defect | Breeding not food-limited (wildlife.hpp:152-153) → irruption/crash; global wildlife extinction in 7/32 device runs, 6/12 4096 runs, mostly by year 2 | R |
| PX-13 | Settlements & agriculture | Partial | 17 fixed site slots world-wide, founders-only builders (construction.hpp:41-52,184) | C |
| PX-14 | Domestication & fishing | Partial | livestock.hpp, freshwater.hpp in D | C |
| PX-15 | Need-driven invention & specialization | Partial | Research is a uniform random pick among affordable techs (discovery.hpp:139-151), not need-driven | C |
| PX-16 | Efficiency, replay, continuity | Partial | Replay verified; full `valid_population` + genealogy scan runs every tick (survival.hpp:209; population.hpp:150-200) | R |
| PX-17 | Behavior/balance validation | Partial | Lab tooling exists; my runs show degenerate equilibria (§6) | R |
| PX-18 | Physical release on Elecrow | Missing | Short-run SD evidence only | D |
| PX-19 | Forestry & primitive materials | Partial | Wood/stone tile stocks; no timber-felling labor in runtime | C |
| PX-20 | Seeded geology & prospecting | Partial | terrain_resources in D; prospecting not in runtime | C |
| PX-21 | Mining & quarrying | Documented, not implemented | mining_work.hpp (108 L) tested in isolation only; `#error` blocks persistence (integrated_checkpoint.hpp:2-4) | C |
| PX-22 | Processing/smelting/alloys | Documented, not implemented | copper_work.hpp not in runtime | C |
| PX-23 | Conditional resource recovery | Partial | terrain_renewal.hpp; soil_fertility in D | C |
| PX-24 | Finite underground layers | Documented, not implemented | Advanced geology lab-only (`PG_ADVANCED_GEOLOGY_LAB_PROBE` → #error in checkpoint) | C |
| PX-25 | Biological restoration (late science) | Missing | — | C |
| PX-26 | Soil fertility, fallow, rotation, fertilizer | Partial | soil_fertility + manure in D (integrated_world.hpp:113-118 conservation check) | C |
| PX-27 | Pollution & disasters | Missing | No wildfire/flood/quake/storm transactions in runtime | C |
| PX-28 | Heredity/adaptation/selective breeding | Partial | Trait/resistance inheritance (lifecycle.hpp:124-139); capability inheritance T-only | C |
| PX-29 | Transport, trade, specialization | Missing (runtime) | ore_logistics.hpp isolated only | C |
| PX-30 | Culture & politics | Missing | — | C |
| PX-31 | Conservation, collapse, archaeology, knowledge loss | Missing | Founders immortal & sole knowledge holders ⇒ no loss | C |
| PX-32 | Integrated causal resource/tech cycles | Partial | 9-10 tech DAG (discovery.hpp:7-51) | R |
| PX-33 | Balanced randomized world admission | Implemented & verified (mechanic) | world_admission.hpp; every seed I ran was admitted | R |
| PX-34 | Individual state from birth | Partial | 6 personality bytes; no memories | C |
| PX-35 | Memory & emotion | Missing | No memory/emotion fields in Citizen (world.hpp:66-124) | C |
| PX-36 | Two-stage probabilistic decisions | Documented, not implemented | utility_ai.hpp pilot only arbitrates idle vs wander (survival.hpp:185-196), and only under probe | C |
| PX-37 | Durable lives & collective emergence | Partial | Death records only; no event history | C |
| PX-38 | Local interaction & information | Partial | Teaching only founder↔founder (discovery.hpp:89-101) | C |
| PX-39 | Communication technologies | Missing | — | C |
| PX-40 | Full progression primitive→space | Documented, not implemented | 147-node catalog, runtime_enabled 0 | R |
| PX-41 | Pacing & deadlock audit | Partial | Progress terminates after 9 techs (R) — itself a deadlock | R |
| PX-42 | Accelerated disposable clock 72× | Partial | Pacer exists; **`cadence` multiplies research opportunity 720× (60 vs 43200), changing outcomes, not just speed** (discovery.hpp:55,138; integrated_sd.cpp:36) | R/C |
| PX-43 | Reproducible experiments/entropy | Partial | Lab tooling + determinism verified | R |
| PX-44 | Historical/scientific accuracy | Partial | See §5 | R/C |
| PX-45 | Deep prehistoric progression | Partial | Fire/tools/shelter/cooking/storage only | C |
| PX-46 | Aptitudes STR/DEX/CON/INT/WIS/CHA | Partial | 5 capabilities (no WIS/CHA/DEX) T-only; not persistable (#error) | C |
| PX-47 | Cascading tech loss & reconstruction | Missing | knowledge_continuity.hpp not in runtime | C |
| PX-48 | Extraordinary events | Partial | exceptional_fall.hpp lab-only | C |
| PX-49 | Full statistics & causal provenance | Missing | Observation holds only the last event (integrated_world.hpp:53-62) | C |
| PX-50 | Permanent individual observatory | Partial | Device pages; death list capped at 512 resident records | C |
| PX-51 | World museum & observer access | Partial | observer_detail_pages.hpp | C |
| PX-52 | Long-horizon extensions | Missing | — | C |
| PX-53 | Save complete authoritative world | Partial | Integrated checkpoint saves D state; T profile unsaveable; no event log | R/C |
| PX-54 | Differentiated flora/fungi | Partial | Rooted forage separation T-only; D uses single food pool | C |
| PX-55 | Every tech grants functional benefit | Partial | Stone-tool benefit probe; most techs only unlock buildings | C |
| PX-56 | Tools, housing, building responsibility | Partial | upkeep/housing T + civilization_beta env; not in D | C |

### 3.3 OBS, BLD, resource-economy and workforce gates

| ID | Short title | Status | Evidence | How |
|---|---|---|---|---|
| OBS-01 | Versioned read-only telemetry from verified checkpoints | Partial | `PG_METRICS_V1` serial JSON after verified save (integrated_sd.cpp:86-93; observer_telemetry.hpp) | C |
| OBS-02 | Authenticated append-only relay | Missing | No relay code in repo | C |
| OBS-03 | Public dashboard | Missing | No web code on this branch (a `website/` exists only on another branch) | C |
| OBS-04 | Event-driven chronicle with stable event IDs | Missing | No event IDs | C |
| OBS-05 | Broadcast view | Missing | — | C |
| OBS-06 | Telemetry on/off equality & overhead | Partial | observer_telemetry_test exists; on/off equality not proven on device | C |
| BLD-01 | Stable building IDs, ruin, history | Partial | 17 fixed slots; IDs are slot indices, reused (construction.hpp:52-66) | C |
| BLD-02 | Households, occupancy, relocation | Partial | housing_occupancy T/beta only; 2 beds/hut | C |
| BLD-03 | Autonomous worker assignment/succession | Partial | building_responsibility T only; careers not in runtime | C |
| BLD-04 | Single-action scheduling, conserved I/O | Partial | One-action-per-tick enforced only for industrial lab path (world.hpp:110-114) | C |
| BLD-05 | Tools, wear, replacement | Partial | construction_tools T/beta only, 2 founder tools (construction.hpp:67-69) | C |
| BLD-06 | Read-only inspection of buildings | Partial | Device serial lines/pages | C |
| BLD-07 | Versioned save/archive/migration of building state | Partial | Versions 1-8 by macro combo; no migration | C |
| ECO-L284 | Prospecting | Documented, not implemented | — | C |
| ECO-L285 | Extraction careers | Documented, not implemented | career_policy.hpp isolated | C |
| ECO-L289 | Infrastructure (mines, wells, timber ops) | Missing | — | C |
| ECO-L292 | Material economy conservation | Partial | Conservation proven in isolated tests (ore_logistics tests) | R |
| ECO-L297 | Need-driven research | Missing (runtime) | discovery.hpp:139-151 random pick | C |
| ECO-L300 | Forest lifecycle | Missing | Wood is a renewing tile number | C |
| ECO-L302 | Qualification of the above | Missing | — | C |
| WF-L579 | Earned progression at 5/10/20 yrs | Documented, not implemented | career_policy.hpp not in runtime | C |
| WF-L581 | Output gains tests | Partial | Isolated tests only | R |
| WF-L583 | Injury/fatality distributions | Missing | No injury DeathCause (world.hpp:140) | C |
| WF-L587 | Controlled mine collapse | Missing | — | C |
| WF-L593 | Persist career/skill state | Missing | `#error` on PG_SKILLS_PROBE in checkpoint | C |

Totals (91 items = 82 MVP boxes incl. LONG-03, 8 acceptance gates, 1 divergence gate): Implemented & verified as a mechanic 2 (PX-02, PX-33); Partial 56; Documented, not implemented 9; Missing 24. None meets its full release acceptance criteria.

---

## 4. Defects

| # | Sev | Defect | Files | Recommended fix | How |
|---|---|---|---|---|---|
| D1 | P0 | Global single-pair conception lottery caps births at ≤32/yr world-wide | core/lifecycle.hpp:35-97; core/reproductive_drive.hpp:46-51 | Evaluate each eligible co-located pair (or each partnered adult) independently per opportunity with per-pair hazard; partnership from relationships.hpp | R |
| D2 | P0 | Device lifetime history cap 512 → permanent reproductive stop | core/world.hpp:134-139; lifecycle.hpp:43; benchmarks/elecrow (no retirement) | Port integrated archive retirement (storage/integrated_archive_retirement.hpp, host_integrated_archive.hpp) to FatSlots; decouple next_citizen_id from array capacity (population.hpp:152) | R |
| D3 | P0 | Hard-coded seeds 42/43 on device | integrated_sd.cpp:178; genesis_trial.cpp:61 | Derive seed from `esp_fill_random`, record it in manifest, show it on screen; allow explicit seed for tests | C |
| D4 | P0 | Knowledge/tech/building ownership limited to the two founders | discovery.hpp:63,89-160; construction.hpp:184-232 | Per-Pixel knowledge (skill_book/knowledge_continuity), any adult may experiment/build/teach; persist per-citizen knowledge | C/R |
| D5 | P0 | Pre-rolled deterministic lifespan 60–80 (validated as invariant) | world.hpp:119; lifecycle.hpp:137; mortality.hpp:44; population.hpp:159; storage/history_segment.hpp:38; history_validation.hpp:14,63 | Replace with hazard model (Gompertz–Makeham + causes), remove 60–80 invariant via versioned migration | R/C |
| D6 | P0 | Genesis-trial (the full-feature device profile) cannot be saved | platformio.ini:187-256 + integrated_checkpoint.hpp:1-70 (#errors) | Collapse probes into one versioned "rules v2" profile that is persistable; or label trial as non-continuous | C |
| D7 | P1 | Checkpoint restore does not validate terrain `biome` (and elevation/moisture); CRC-valid corrupt file → out-of-bounds read | storage/integrated_ecology_fields.hpp:24; core/terrain_renewal.hpp:42; integrated_world.hpp:64-136 | Range-check biome in `valid()`; better: regenerate terrain from seed on load and compare digest | R (fuzz) |
| D8 | P1 | `cadence` changes research rate 720× (normal 43200 vs accelerated 60) — acceleration alters outcomes; device always uses 60 | discovery.hpp:55,138; integrated_sd.cpp:36; lab runs | Make research opportunity a biological-time rule independent of wall-clock acceleration; accelerate by ticks/second only | R |
| D9 | P1 | Wildlife breeding not food-limited → irruption & global crash within 2 years | core/wildlife.hpp:152-153,162-205 | Density- and condition-dependent fecundity (wildlife_condition probe), spatial refugia, starvation-before-breeding ordering | R |
| D10 | P1 | Human food and wildlife forage share one `Tile::food` pool; human success requires wildlife extinction (bimodal outcomes) | world.hpp:18-20; terrain_renewal.hpp | Promote rooted-forage separation (PX-54) into D profile | R |
| D11 | P1 | Pregnancy lost if *either* parent dies (incl. non-gestating partner) | lifecycle.hpp:180-186 | Bind gestation to one gestational parent (owner decision on sex model) | C |
| D12 | P1 | Autosave blocks loop ~3.3 s every 60 s on device (254 KB full image) | autosave_clock.hpp:11; INTEGRATED_SD_EVIDENCE.md | Incremental/delta saves, larger interval at 1 tick/s, save on a separate task with a snapshot copy in PSRAM | D |
| D13 | P1 | Host refuses to run a degraded (one-slot) world with no repair path; device continues — inconsistent policy | storage/host_archive_cycle.hpp:17; integrated_sd.cpp:243 | Define "re-establish redundancy" transaction: rewrite the bad slot from the good one after verification | R |
| D14 | P1 | Fixed processing order (founders, then ascending ID) gives systematic first-mover advantage on contested tiles | survival.hpp:209-236 | Seeded per-tick permutation or simultaneous reservation phase (the handoff's own P0 #1) | C |
| D15 | P1 | Founder 2 always walks to Founder 1 (scripted asymmetry) | survival.hpp:152-161 | Symmetric rule (both move halfway, or need-based) | C |
| D16 | P2 | Only 17 building sites and 9 huts world-wide; site slot = ID, reused | construction.hpp:41-66 | Dynamic bounded registry with monotonically increasing IDs | C |
| D17 | P2 | Full `valid_population` (index + genealogy over all live+archive) every tick | survival.hpp:209; population.hpp:150-200 | Validate at save/load boundaries + incremental invariants per tick | C |
| D18 | P2 | Python tests depend on cwd/import style | lab/test_*.py | Add `lab/__init__.py` or conftest; run via one documented command | R |
| D19 | P2 | Global mutable `disease_sink` hook | core/disease.hpp:21-22 | Pass sink via context; avoid global state | C |
| D20 | P2 | Purpose fixed by personality argmax at adulthood (deterministic ties) | world.hpp:153-158; lifecycle.hpp:166-172 | Weighted, opportunity-driven occupation (career_policy) | C |

---

## 5. Findings by area

### 5.1 Architecture, redundancy and incomplete integration
- **~90 `PG_*` compile-time macros** select behavior (`grep`), ~70 of them `_PROBE`. integrated_world.hpp, world.hpp and population.hpp are dense `#ifdef` lattices; Citizen layout, Action enum and validator change per profile. 20+ PlatformIO envs; each Elecrow variant writes to a different SD directory (integrated_sd.cpp:24-35). This is the single biggest maintainability risk: the "product" is a combinatorial set of incompatible worlds.
- **Integration gap**: careers, labor demand, mining, ore logistics, copper, relationships, utility AI, skill book, knowledge continuity, predator/wildlife encounters, natural-balance mortality, aptitude — **≈1,100 lines in 20 headers that no runtime includes**.
- **Duplicate mechanisms**: three mortality models (fixed lifespan, `senescence.hpp` modern-curve, `natural_balance_mortality.hpp` normal-shaped); three checkpoint formats (`PGCP` legacy World, `PGCI` integrated, `PGIA` integrated archive) plus identified slots (`.pgid`); host and FAT slot adapters duplicate read/write logic; two "purpose" selectors (choose_purpose vs adult_inclination).
- **Tech catalog disconnected**: lab/technology_catalog.json (147 nodes) vs 10 hard-coded techs in a 16-bit mask (discovery.hpp:7-51; `static_assert(tech_count<=16)`).
- **History**: 1,081 commits in 5 days by one author, 68 subject lines repeated 2–6× (e.g. six identical "Enforce shared per-citizen industrial action admission" commits at 21:26), branch is 1,077 commits ahead of `main` with 0 merged; 22 draft PRs open, none merged. No reverts; no TODO/FIXME markers.

### 5.2 Scientific and historical accuracy
- **Mortality**: Hunter-gatherer data (Gurven & Kaplan 2007) show modal adult age at death ~68–78 with high juvenile mortality; the lab "primitive median 45" with a normal-shaped hazard (natural_balance_mortality.hpp:11-25) understates adult survival and is not Gompertz-shaped. `senescence.hpp` uses roughly modern-life-table values (2/1000 at 40 → 200/1000 at 90) with no technology mapping, contradicting "technology benefits only with actual access".
- **Observed demography (R)**: 50–53% of deaths under 2 (plausible for foragers: ~20–30% infant + child mortality is typical, so this is high), but ~0% old age and ~0% disease. Real forager cause mix: infectious/parasitic illness ≈ 70% of deaths, violence/accidents ≈ 20%; starvation is a minority cause. The sim inverts this.
- **Fertility ceiling**: ~21 births/yr in 330–430-person worlds is a crude birth rate of 50–63/1000 — high but plausible for natural fertility — yet it is fixed by a constant, not by population (D1).
- **Gestation**: default 16,200 ticks (4.5 months biological); 31,500 (38 wk) only under `PG_REALISTIC_GESTATION_PROBE` (world.hpp:144-152).
- **Ecology**: herbivore groups grow +25%/pulse to a per-tile cap regardless of forage (wildlife.hpp:152-153) → 7× growth in 1.7 years then crash to zero. Real ungulate irruptions (e.g. St Matthew Island reindeer) occur on isolated islands; continental populations persist through density-dependent recruitment and spatial refugia.
- **Technology order**: fire and stone tools have no prerequisites and 70% success in 30 work ticks (discovery.hpp:37-38); farming follows food storage at 35%. Archaeologically, fire control (~1 Mya) and stone tools (~3.3 Mya) predate shelter/storage by hundreds of millennia; here all 9 arrive in 14–24 years. Fine as an accelerated fiction, but it undermines "no fixed invention dates": discoveries land on a deterministic yearly grid (x.08 yr) because research opportunity is once per `cadence`.
- **Climate**: four equal seasons and regional weather states modify renewal; no temperature, no cold exposure, no drought-flood hydrology events in runtime.

### 5.3 Simulation realism, emergence, and degenerate equilibria (R)
- **Bimodal outcome**: in 32 device-profile seeds, 7 "boom" worlds (wildlife extinct by year 2, humans hit the 256 active cap in ~44–49 yrs) vs 25 "trap" worlds (10–30 living for 200+ years). In 12 × 4096 runs, 6 boom (plateau 334–426 living, ~21 births/yr each) vs 6 trap (6–32 living). Divergence is driven by whether wildlife crashes, not by Pixel decisions.
- **Terminal states**: all 32 device worlds reached `capacity_stop`; afterwards the only possible long-run state is two immortal founders forever.
- **Tech stasis**: all 9 techs known by year 14–24 (normal cadence) or within the first month (accelerated), then nothing further can happen.
- **Scripted elements**: founder-2-follows-founder-1; one experiment world-wide at a time (`Experiment job` single slot, discovery.hpp:57-61); one construction site at a time (integrated_world.hpp:116); fixed iteration order; argmax purpose. None are random-seed driven.
- **What is good**: RNG streams are separated by domain and identity-hashed rolls (senescence.hpp:23-29) avoid cross-system perturbation — a sound basis for controlled perturbation experiments.

### 5.4 Performance and Elecrow limits
- **Target**: Elecrow CrowPanel 7" ESP32-S3 (FCC 2BDNA-AP08), PlatformIO `esp32-s3-devkitc-1`, 4 MB flash / 8 MB OPI PSRAM (platformio.ini:1-21), 800×480, SD card. Exact board revision unverified per docs/HARDWARE.md.
- **Memory (host sizeof, R)**: default World 120,840 B; integrated State 320,896 B; civilization-beta State 329,824 B; 4096-profile State 1,411,640 B. All fit 8 MB PSRAM; device evidence shows ~8.0 MB PSRAM free and 311 KB internal free at population 2 (D).
- **CPU**: host ~5.5–11 µs/tick average (population 8–250, loaded box). ESP32-S3 @240 MHz will be roughly 10–30× slower — fine at 1 tick/s, likely fine at 72×, but unmeasured at mature population (D17 per-tick validation grows with history).
- **Storage wear**: 254 KB full checkpoint every 60 s ⇒ ~366 MB/day, ~134 GB/year to SD, with FAT/directory sectors rewritten ~1M times/yr. Survivable on a quality high-endurance card, risky on a generic card over 5 years; SD power-loss behavior under FAT is not atomic (acknowledged in fat_identified_slots.hpp:12-14).
- **Save latency**: 3.3 s blocking writes measured on device (INTEGRATED_SD_EVIDENCE.md) for a 2-Pixel world.
- **Overflow/drift**: tick is u64 (no practical overflow); counters u64; `Tile` stocks u16 with caps. Terrain uses float noise (terrain_probe.hpp:24-39) with `-ffp-contract=off` in device builds — host/device bit-equality is plausible but **not demonstrated on hardware**.

### 5.5 Data integrity, persistence, recovery
- Strong: CRC32 + magic + version + rules + generation; strict decode; A/B; readback verify; identity manifest checked before each save (integrated_sd.cpp:146-151); reset requires typed confirmation bound to UUID and refuses official worlds (reset_transaction.hpp, integrated_sd.cpp:63-70).
- Gaps: no migration code at all — `supported_rules` accepts only exact rules (or 1→2) (integrated_checkpoint.hpp:121-123); different feature sets write to different directories; no general event log (PX-49) — only death records; one-slot degraded state has no repair (D13); terrain not validated (D7); RNG state is persisted (world_codec_fields), good.

### 5.6 Security, maintainability, production readiness
- No secrets found in tree; MIT license; FastNoiseLite MIT vendored; CI permissions `contents: read`; actions pinned by tag (not SHA); PlatformIO and platform versions pinned.
- Host-core CI triggers on `main` pushes and PRs only — direct pushes to feature branches without a PR are not tested.
- Error handling: storage uses exceptions; device halts simulation with on-screen reason on any storage error (integrated_sd.cpp:79-85) — safe, but no watchdog/auto-retry policy documented in code.
- Touch reset on device test worlds (observer_settings.hpp:18-58) conflicts with HARDWARE.md "No touchscreen … destructive reset" — needs owner reconciliation (the handoff already flags it).
- Docs: 68 Markdown files, many 2–10-line "contracts"; MVP.md is 123 KB of very long lines — hard to review; MASTER_TRACKER is the de-facto changelog.

### 5.7 Missing features / overlooked scenarios
- Power loss *during* SD write on real hardware; SD card removal/replacement mid-run (identity re-check exists, recovery path untested); card full; clock/millis wrap (esp_timer is 64-bit — fine).
- What happens at u16 tile caps when many builds/transfers target one tile.
- Population pressure at the 254 active cap: conception blocked, but no emigration/off-world archive in runtime.
- No sex/gestational-parent model (death_validation.hpp:15) — any two adults may conceive; owner policy, but it affects demographic realism and D11.
- No injury/accident/predation/violence death causes (world.hpp:140).
- No day/night behavioral cycle in the simulation (display only).

---

## 6. Long-horizon simulation results (R)

| Suite | Runs | Outcome |
|---|---|---|
| Device profile (254 active / 512 lifetime), research cadence 60, 500 yr target | 32 | 32/32 `capacity_stop`; median 224 yrs; median peak living 27; 7 boom worlds (peak ≈250 at 44–49 yrs) |
| Device profile, normal research cadence 43200, 300 yr target | 8 | 8/8 `capacity_stop`; 3 boom; all 9 techs by yr 14–24 |
| 4096 profile (disposable), cadence 60, 300 yr target (7 runs stopped early to save time) | 12 | 6 boom plateau 334–426 living with ~21 births/yr; 6 trap at 6–32 living |
| Natural-balance mortality lab (4096, median-45 hazard), 300 yr target, partial | 7 | Median peak 30 living; old age now 7.8% of deaths, starvation 71.9%, dehydration 20.0%, disease 0.0% — the hazard model alone does not fix the deprivation-dominated cause mix |

Death causes (device suite, 15,000+ deaths): starvation 60.3%, dehydration 39.3%, childbirth 0.3%, disease 0.1%, old age 0.0%; under-2 deaths 50.5% of all deaths. 4096 suite: starvation 79.8%, dehydration 18.6%, old age 1.5%.

---

## 7. Prioritized production-readiness plan

### P0 — must fix before any further qualification run
1. **Per-pair/per-individual fertility instead of a global lottery.** Files: core/lifecycle.hpp:35-97, core/reproductive_drive.hpp, core/relationships.hpp (integrate). Change: each eligible partnered pair gets its own conception hazard per opportunity from its own RNG-derived roll; remove the single `first/second` reservoir. Acceptance: (a) doubling eligible pairs on a controlled fixture roughly doubles expected conceptions (±10%, 1,000 trials); (b) 4096-profile boom worlds no longer converge to one births/yr value across seeds; (c) existing replay/determinism tests still pass.
2. **Unbounded lifetime history on the device.** Files: storage/integrated_archive_retirement.hpp, storage/host_integrated_archive.hpp → new FAT adapter; core/population.hpp:150-153; core/lifecycle.hpp:43; benchmarks/elecrow/src/integrated_sd.cpp. Change: device retires death records into immutable SD segments bound to the checkpoint generation; capacity checks use active population only. Acceptance: device-profile lab run of 32 seeds × 1,000 yrs has zero `capacity_stop`; power-cut during retirement (host fault injection) recovers to a consistent generation; observer can page deaths beyond 512.
3. **Per-device random seed.** Files: integrated_sd.cpp:171-185, genesis_trial.cpp:61, storage/identity_manifest.hpp. Change: seed from hardware RNG, persisted in the manifest and checkpoint, displayed; explicit test seed only via serial command. Acceptance: two fresh boots produce different accepted seeds; restore keeps the original seed; test asserting seed≠42 default.
4. **Mortal knowledge and work.** Files: core/discovery.hpp, core/construction.hpp, core/skill_book.hpp, core/knowledge_continuity.hpp, storage codecs. Change: knowledge per Pixel (bounded mask/IDs), any eligible adult may experiment, build, teach; founders keep personal knowledge; persist and migrate. Acceptance: fixture where founders are incapacitated and mortals still discover/build; scenario where the last holder of a tech dies and the tech is lost, then rediscovered; checkpoint round-trip.
5. **One persistable rules profile; retire the probe lattice.** Files: core/integrated_profile.hpp, integrated_world.hpp, world.hpp, population.hpp, storage/integrated_checkpoint.hpp, platformio.ini. Change: freeze "rules v2" = the qualified subset of probes as unconditional code, delete the rest or move to `lab/`; single checkpoint version with a real migration function from v1. Acceptance: `grep -c '#ifdef PG_.*_PROBE' core` drops by >80%; the Elecrow flagship env both runs all approved features and saves/restores them; migration test loads every committed v1 fixture.
6. **Hazard-based mortality with causes.** Files: core/mortality.hpp, world.hpp:119/140, lifecycle.hpp:137, population.hpp:159, storage/history_*.hpp. Change: Gompertz–Makeham baseline + infection, injury, predation, exposure; technology/medicine modifies hazards only with access; drop the 60–80 invariant via migration. Acceptance: 32-seed suite cause mix within agreed forager bands (e.g. infection 40–75%, injury/violence 10–30%, starvation <20%); no hard max age (a test that survival past 100 is possible but rare); fixed-lifespan invariant removed with migration test.

### P1 — next, before private beta
7. Validate all decoded state (biome/elevation/moisture ranges or regenerate-and-compare terrain digest). Files: integrated_world.hpp:64-136, storage/integrated_ecology_fields.hpp. Acceptance: the fuzz harness (`pg_scratch/fuzz.cpp`, 100k cases) runs clean under ASan/UBSan.
8. Decouple research rate from acceleration (D8). Files: discovery.hpp, integrated_sd.cpp:36. Acceptance: same seed at 1× and 72× produces identical state at equal ticks.
9. Food-limited wildlife breeding and separate forage pool (D9, D10). Files: wildlife.hpp, wildlife_condition*.hpp, terrain_renewal.hpp. Acceptance: nature-only control on 32 seeds × 500 yrs has <5% global herbivore extinction; human-present runs no longer bimodal on wildlife extinction.
10. Simultaneous/shuffled action resolution (D14) and symmetric founder reunion (D15). Acceptance: contested-tile fixture shows no ID-order bias (chi-square over 10k trials).
11. Device save path: delta or chunked saves off the sim task; ≥5 min interval at 1 tick/s; measured write volume. Acceptance: tick jitter <50 ms during save; projected SD writes <20 GB/yr.
12. Degraded-slot repair transaction (D13). Acceptance: corrupt slot is rewritten from good slot and both verify; tested with fault injection.
13. Physical qualification: power-cut-during-write test rig, 72 h soak, cross-device (host↔ESP32) checkpoint byte equality of terrain and state.
14. Observatory MVP (OBS-02..05): authenticated relay, read-only dashboard, event IDs. Acceptance: telemetry on/off state equality on device.

### P2 — maintainability and depth
15. Merge strategy: squash duplicate commits, land a reviewed baseline on `main`, CI on all branch pushes.
16. Make lab Python tests import-stable; single `make test` entry.
17. Remove global `disease_sink`; consolidate checkpoint formats; delete unused headers or move to `lab/experimental/`.
18. Connect lab/technology_catalog.json to runtime (generated tables) with stable tech IDs (PR #20/21 work).
19. Event log with stable event IDs (PX-49) feeding chronicle and museum.
20. Climate/temperature/exposure, disasters (PX-27), culture/relationships (PX-30/35).

---

## 8. Could not verify
- Physical Elecrow behavior (display, touch, SD timing, PSRAM peaks, thermal, power-cut) — no hardware access; relied on repo evidence files.
- Host↔device bit-for-bit determinism (float terrain on Xtensa).
- Elecrow CI for 9db4328 passed, but it only compiles firmware; nothing in CI runs on hardware.
- Natural-balance lab suite: only 7 of 12 seeds ran (5 stopped mid-run to finish the report); results are partial.
- Historical PR discussions/issue #2 contents (read PR titles only).
- 5-real-year-equivalent (~3,650 sim-year) run and 72 h soak.
