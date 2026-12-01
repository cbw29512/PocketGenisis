# PocketGenesis consolidation review (2026-11-30)

Target: `cbw29512/PocketGenisis` @ `experiment/natural-balance-lab` `9db43283d510a1265550cf00df649ed9dd08d238`. This is a read-only review: no source, test or doc file in the repo was modified.

| File | Contents |
|---|---|
| `PocketGenisis_audit_2026-11-30.md` | Phase-1 independent audit |
| `plan.md` | Consolidated architecture and remediation plan: phases S0–S9, mechanic integration, failure scenarios, owner decisions |
| `traceability_matrix.csv` | 176 requirements → file:line, functions, profiles, tests, status, evidence, gap, plan step, P0 link (rebuild: `python3 tools/build_matrix.py <repo> traceability_matrix.csv`) |
| `mechanic_dispositions.csv` | Adopt/adapt/defer/retire for all 93 `PG_*` macros |
| `schema/schema.md`, `schema/pocketgenesis_world_v2.schema.json` | Unified world schema v2, validation, versioning, migration |
| `tick_architecture.md` | R1 as-built order, R2 phase order, determinism, RNG, fixed-point, host/device |
| `p0_repro/` | Runnable repro and regression harnesses for P0-1…P0-8 (`bash p0_repro/run_all.sh <repo>`) |
| `calibration.md` | Cited scientific calibration mapped to parameters |
| `elecrow_budgets.md` | RAM/PSRAM, flash, SD, wear, ms/tick, ticks per day, longevity |
| `checklist.md` | Production-readiness acceptance criteria |
| `bench/` | Host benchmark and size-probe sources |
| `evidence/` | Logs and summaries from runs in this review and phase 1 |
| `tools/` | Matrix builder, dispositions, phase-1 analysis scripts |
