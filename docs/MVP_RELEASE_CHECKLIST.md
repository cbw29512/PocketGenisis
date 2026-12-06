# PocketGenesis — active MVP release checklist
Owner direction 2026-12-06: complete the agreed MVP, correct statistical realism, audit before expanding scope. This is an execution index, not a replacement for owner decisions in [MVP.md](MVP.md). Resolve conflicts using the latest explicit decision; keep historical requirements and evidence. No additional launch feature is introduced here.

## Definition of done and sequence

| Gate | Required result | Evidence / current status |
| --- | --- | --- |
| 1. Baseline | Three 100-year Arm E seeds, fixed revision, restart, exact historical records | NucBox run in progress; seed 1 recovered from interruption; year 60 owner report is preliminary |
| 2. Demography | Cohort mortality, exposure denominators, parent/child outcomes and cause reconciliation | [Demographic plan](../lab/DEMOGRAPHIC_CALIBRATION_PLAN.md); new segmented audit candidate |
| 3. Health and hazards | Actual cause attribution, local infectious and environmental exposures, injury, prevention and care | [Health calibration](HEALTH_CALIBRATION_GATE.md), [shared injury](SHARED_INJURY_CONTRACT.md), [disease evolution](DISEASE_EVOLUTION_CONTRACT.md); incomplete |
| 4. Economy and civilization | Existing approved nutrition, ecology, resources, retained technology, buildings, persistent careers, travel, social and governance mechanics; executable rather than catalog-only | [Civilization diversity](CIVILIZATION_DIVERSITY_CONTRACT.md), [career selection](CAREER_SELECTION_CONTRACT.md); incomplete |
| 5. World events | All named D1000 events, actual qualified consequences, neutral narrative only, extinction-only founder recovery | Arm F candidate; catastrophic effect binding incomplete |
| 6. Records and observer | Stable individual/settlement identities, complete attributable histories, actual statistics, no invented zeros, read-only observer | Segment evidence exists; semantic coverage and live observer integration incomplete |
| 7. Scale and release | Profile measured hot paths, deterministic optimization, 100-year matched tests then qualified 10,000-year trial; physical Elecrow verification | Not ready; 4,096-slot disposable profile is not production scalability proof |

## Architectural guardrails
One authoritative state, one transaction per effect, shared eligibility, probability, injury, health and archive paths. New data does not imply new resolvers. No calendar-era bonuses, population director, forced deaths, new RNG without versioning, observer mutation or silent loss of historical evidence. Document mechanics, dependencies, units and tests in focused contracts; do not grow the historical MVP ledger with repeated implementation details. Individual d100 and aggregate d1000 remain the owner convention; retain declared legacy precision until an audited migration. Prefer bounded local queries and scheduled pulses to per-tick all-pairs work. Maintain exact-head CI and independent replay. No change to running baseline or official firmware.

The checklist is ordered by dependency, not by claiming all requirements are already implemented. Full MVP remains unqualified until all applicable owner-approved gates pass.
