# PocketGenesis — active MVP release checklist
Owner direction 2026-12-06: complete the agreed MVP, correct statistical realism, audit before expanding scope. This is an execution index, not a replacement for owner decisions in [MVP.md](MVP.md). Resolve conflicts using the latest explicit decision; keep historical requirements and evidence. No additional launch feature is introduced here.

## Definition of done and sequence

| Gate | Required result | Evidence / current status |
| --- | --- | --- |
| 1. Baseline | Three 100-year Arm E seeds, fixed revision, restart, exact historical records | Earlier owner-reported NucBox run is preliminary; current-revision 100-year qualification not verified |
| 2. Demography | Cohort mortality, exposure denominators, parent/child outcomes and cause reconciliation | [Demographic plan](../lab/DEMOGRAPHIC_CALIBRATION_PLAN.md); E–I matched 25-year evidence qualified; historical calibration outstanding |
| 3. Health and hazards | Actual cause attribution, local infectious and environmental exposures, injury, prevention and care | Shared injury, wilderness wildlife and paid-work accident pilots qualified; isolated late water conflict runtime and pulse coverage qualified; authoritative pre-action arbitration, general social encounters and calibration incomplete; [health gate](HEALTH_CALIBRATION_GATE.md), [disease evolution](DISEASE_EVOLUTION_CONTRACT.md) |
| 4. Economy and civilization | Existing approved nutrition, ecology, resources, retained technology, buildings, persistent careers, travel, social and governance mechanics; executable rather than catalog-only | [Civilization diversity](CIVILIZATION_DIVERSITY_CONTRACT.md), [career selection](CAREER_SELECTION_CONTRACT.md); incomplete |
| 5. World events | All named D1000 events, actual qualified consequences, neutral narrative only, extinction-only founder recovery | Arm F candidate; catastrophic effect binding incomplete |
| 6. Records and observer | Stable individual/settlement identities, complete attributable histories, actual statistics, no invented zeros, read-only observer | Segment evidence exists; semantic coverage and live observer integration incomplete |
| 7. Scale and release | Profile measured hot paths, deterministic optimization, 100-year matched tests then qualified 10,000-year trial; physical Elecrow verification | Not ready; 4,096-slot disposable profile is not production scalability proof |

## Architectural guardrails
One authoritative state, one transaction per effect, shared eligibility, probability, injury, health and archive paths. New data does not imply new resolvers. No calendar-era bonuses, population director, forced deaths, new RNG without versioning, observer mutation or silent loss of historical evidence. Document mechanics, dependencies, units and tests in focused contracts; do not grow the historical MVP ledger with repeated implementation details. Individual d100 and aggregate d1000 remain the owner convention; retain declared legacy precision until an audited migration. Prefer bounded local queries and scheduled pulses to per-tick all-pairs work. Maintain exact-head CI and independent replay. No change to running baseline or official firmware.

The checklist is ordered by dependency, not by claiming all requirements are already implemented. Full MVP remains unqualified until all applicable owner-approved gates pass.

## Verified integration update (2026-12-07)
At revision `823413548c641841cb5cee7b8fa329e42821a41f`, PRs #154–159 are merged. The latest conflict physical-consequence PR passed six triggered workflows; it does not activate a live conflict schedule. The last matched 25-year E–I gate (#157) passed all fifteen simulations and the comparison. The next outstanding health gate is conflict evidence, live action ownership and isolated/combined calibration. Continue with persistent employment and advancement, technology effects and costs, social/governance and warfare, named catastrophic consequences, records/observer completeness, then comprehensive audit and scale qualification. This index does not count an isolated candidate as a completed runtime mechanic or certify any new NucBox/device run.

### Verified qualification update
PRs #160–163 are now merged through `41edf840fde2b01f6eb5b74ed5f222308f8300ab`. Conflict receipts, independent replay, isolated late-water runtime and paired projected-pre-action/actual-late coverage are qualified. PR #163 passed all nine triggered workflows, including fifteen matched-seed 25-year simulations and the comparison; merged tree `14474c38d820c26826d9566830864f760f35aab5` matches its qualified head. This does not qualify pre-consumption arbitration, two-sided physical resolution, generalized relationship behavior, combined hazards, 100-year NucBox readiness or firmware release. The full MVP gate remains open.


## Owner clarification — close integration debt before statistical tuning (2026-12-07)
The earlier baseline-first order above is superseded for release calibration. Short deterministic smoke, parity, regression and fault-injection runs remain necessary during development; they are not permission to tune weights. Gate order:
1. Integrate existing approved MVP mechanics and remove duplicate owners: shared hierarchical dice, all actual exposure/health pathways, injury/recovery with real care, resources, careers, technology effects, social/governance/warfare, event effects and durable histories. Resolve conflicting branches and incomplete runtime bindings. Candidate-only proposals are not integrated mechanics.
2. Audit actual opportunity cadence, conditional probabilities, conservation, stable identities, checkpoint and evidence schemas, reader coverage, replay, corrupted or missing evidence, resource bounds and firmware compatibility. Keep a tracked blocker per unresolved owner. Close all release-blocking debt; explicitly distinguish later feature expansion from defects in agreed MVP.
3. Freeze a clean merged revision and statistical configuration. Run three fresh 100-year matched seeds with restart and independent evidence. Compare measured age-specific exposures, actual event counts, economy, population, health and technology against reference evidence. Do not resume the stopped NucBox world under changed rules.
4. Only then adjust statistical tables as separate versioned experiments with matched controls and holdout seeds. Optimize and security-audit without altering qualified outcomes; requalify the final profile for 100, 1000 and 10000 simulated years before device deployment.

Current merged foundation d5db9345ea12f37fc6e9044deadb74b221e6d631 includes combined disease/wildlife/work injury candidate, recovery lookup and actual injury-severity evidence. PR 177 integrates shared probability, age-specific exposure and observer origin display; pending exact combined head. PR 179 adds episode state and an explicit ordinary-healing ceiling in legacy and deprivation-clock mortality paths; tests cover real mortality callback, deprivation and unrelated healing. The ceiling defaults to 100; no runtime wound ledger is bound yet. Outstanding: multiple wound accounting, persistent checkpoint ownership, treatment eligibility and operating medicine, all remaining actual hazard/economy/social/event bindings, full audit, long-run storage/scaling and physical verification. No statistical tuning or long-run calibration authorized by these increments.


## Source and CI audit — 2026-12-07
Merged revision 3bae6942357cd6ffd105c5bcf16d34e632c6f1f9 incorporates PR 177 with ten successful workflows; PRs 171, 173 and 175 are merged by ancestry. PR 179 head bf771c06f1f9d9833a37e1b7e6a74bb2fa94babd failed mortality attribution (run 47974249003): the nonfatal hazard fixture used a 99-tick-old direct Founder child with watcher protection enabled. Preserve protection; use an actual adult and explicitly test Eden refusal. The wound decoder also needed the active-event uniqueness invariant already enforced by admission; validate duplicate IDs even when chronology differs, with recomputed-CRC negative test. Both fixes submitted; exact new-head CI required.

| Open release debt | Actual inspected state | Exit evidence |
| --- | --- | --- |
| Injury recovery | Candidate transactions and component only; predator/work default admission unchanged | Registry, actual raw draw and care selection, scheduled assessments, retries, death cleanup, healing ceiling binding, composite checkpoint and durable receipts |
| Combined hazards | Local conflict runtime compile guard excludes wildlife/work | Disjoint identities, one mortality owner, actual pre-action/late outcomes and combined matched tests |
| Medicine and other technology | lab/technology_catalog.json contains 156 planned design nodes; legacy executable discovery is separate | Actual local knowledge, qualified staffing, resources, deployment and benefits/penalties through existing owners |
| Careers | Eight role IDs in career_role_registry; project and paid-task receipts, not general permanent employment | Persistent assignment, training, annual review, displacement and actual vacancies |
| World events | Shared spectrum selects proposals, not automatic consequences | Bind reserved catastrophe and discovery effects to existing causal owners; no fabricated deaths or goods |
| Storage/scale | Fixed host 4096 active / 8192 resident archive slots; external retirement implemented | Full save-time cost measurement, larger backend design and long-run qualification |
| Observer/device | Origin display merged; PR 110 touch inspection remains open; actual full-run observatory export incomplete | Reconcile draft, physical touch, portable restore and unattended soak |
| Statistical qualification | No current full-MVP 100-year run; runner accepts 25/100 only | Close integration debt, freeze exact profile, matched 100-year calibration, then extended 1000/10000 qualification |

This is a targeted source/CI audit of inspected owners, not a full security or performance certification. No statistical coefficient changes or long-run calibration.


## Connected host profile audit — current development candidate
The earlier source audit exposed that recovery, water treatment, workplace roles and annual review were separately selectable but no common host entrypoint enabled them. PG_LAB_MVP_WIRING_EXPERIMENT in tools/lab_full_profile.hpp now selects the existing Arm L foundations plus combined conflict, recovery, water treatment and economic workplace/review extensions. Conflict gate, escalation and damage values must be supplied explicitly; the old 500/500/100 stress fixture is not an approved balance setting. No default profile, scheduled qualification arm or firmware flag changed. Do not run this profile until the owner authorizes integrated qualification; this switch is not a compile/pass claim.

Audit repair: observer hazard cause labels must reference the actual *_deaths columns, not the live wildlife stock. Completed legacy exports include only the totals present in their schema. Paid water treatment is now required in committed segments even if someone rewrites a manifest to omit it. Recovery registry grows geometrically rather than requesting an allocation on every new patient. No statistics changed. The existing Building history CI failure on f225186 was inspected (death reconciliation); corrected in this candidate, not yet qualified.

Still open: compile and exact-head qualification of the combined flags; independent recovery replay and source coverage; medical provider and water service attribution; full working-year definition and measured surplus/retirement support; actual sanitation/pollution, governance/trade/war and physical catastrophic events; catalog breadth and physical device readiness. The existing bounded 16 MiB checkpoint and fixed per-injured-person ledger also require a worst-case capacity audit before scaling claims. No full-engine debt-free claim.
