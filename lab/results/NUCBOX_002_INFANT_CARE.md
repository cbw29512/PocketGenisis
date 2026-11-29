# NucBox physical experiment 002 — infant-care comparison
Operator-reported terminal evidence, 2026-11-28 local / 2026-11-29 UTC.
Run 06d50f33fe4f41c89361c3bb7ae2188b; same image as experiment 001 per operator transcript, infant-care profile, 100 years, seeds 0..3, four sites, cadence 60. All 16 complete; no failures, capacity stops, or unavailable sites. Wall time 255.187 seconds. Not independently retrieved raw CSVs.

| Seed | Site | Aptitude living | Care living | Aptitude under2 deaths | Care under2 deaths | Aptitude deaths | Care deaths |
|---|---|---:|---:|---:|---:|---:|---:|
| 0 | forest | 10 | 349 | 87 | 175 | 257 | 1055 |
| 0 | grassland | 58 | 3 | 131 | 181 | 458 | 218 |
| 0 | lowland | 12 | 314 | 138 | 120 | 218 | 494 |
| 0 | natural | 9 | 6 | 121 | 130 | 215 | 208 |
| 1 | forest | 15 | 60 | 113 | 83 | 206 | 284 |
| 1 | grassland | 64 | 387 | 132 | 124 | 377 | 1070 |
| 1 | lowland | 3 | 333 | 126 | 113 | 217 | 1140 |
| 1 | natural | 369 | 51 | 154 | 124 | 1071 | 472 |
| 2 | forest | 12 | 3 | 111 | 140 | 214 | 206 |
| 2 | grassland | 10 | 10 | 112 | 120 | 208 | 207 |
| 2 | lowland | 27 | 5 | 122 | 104 | 234 | 201 |
| 2 | natural | 9 | 10 | 107 | 91 | 217 | 200 |
| 3 | forest | 378 | 379 | 112 | 112 | 1102 | 1119 |
| 3 | grassland | 362 | 370 | 150 | 104 | 1073 | 1058 |
| 3 | lowland | 369 | 432 | 152 | 105 | 1104 | 1011 |
| 3 | natural | 429 | 9 | 127 | 160 | 1017 | 212 |

Totals: aptitude 2136 living incl founders, 2104 mortals, 10292 births, 8188 deaths, 1995 under-two deaths; care 2721 living incl founders, 2689 mortals, 9155 deaths, 1986 under-two deaths; inferred care births 11844 from demographic balance (verify against CSV). Nine higher final population, six lower, one unchanged. Under-two death counts lower in nine, higher in six, unchanged in one. These are not age-specific mortality rates and the aggregate increase does not establish causal effectiveness. Profiles differ in aptitude and infant care, not a clean intervention pair. Run same-image baseline with identical seeds/sites/horizon/cadence; compare baseline vs each separately. Compute completed two-year birth cohorts from pixel birth/death records with fatal births retained, censored recent births excluded, verify unique identities and aggregate reconciliation. Report time series, causes, resource/service use and matched seed outcomes. Do not select rules by maximizing population. Seed 2 remains weak across sites; do not infer cause. Four seeds are exploratory only.

Operator hardware observation: RTX 5060 Ti, 16311 MiB total, 9579 MiB used, 0% GPU utilization at snapshot, Ollama using 9558 MiB. CPU-only lab measured 400% CPU and ~20 MB memory on a running four-job cohort. No GPU work or changes to other services authorized. Profile before acceleration.
