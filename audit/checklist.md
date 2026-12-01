# Production-readiness checklist (measurable acceptance criteria)

Each item lists its criterion, how it is measured, and the plan step that delivers it. **Release requires every item to be Verified.** Population-level demographic or ecological numbers are **never** release gates. They are reported for scientific review only (calibration.md validation bands).

## A. Integrity and safety
| ID | Criterion | Measurement | Step |
|---|---|---|---|
| A-1 | All 8 P0 regression harnesses pass | `bash audit/p0_repro/run_all.sh .` exits 0 under UBSan and ASan | S1–S6 |
| A-2 | No UB on corrupted input | 1,000,000 mutated checkpoints (p0_07b style, CRC repaired) give 0 sanitizer reports and 0 crashes; every invalid file is rejected or valid-and-safe | S1 |
| A-3 | Load refuses unknown rules | P0-8 cross-load is rejected 100% for each of the 93 macro permutations used by a shipped profile | S2 |
| A-4 | Device seed has entropy | 100 consecutive device world creations give 100 distinct requested seeds; the accepted seed is recorded | S1 |
| A-5 | Conservation | Food, water, meat, materials and wildlife ledgers balance exactly at every save across 32 seeds × 500 y | S2/S7 |
| A-6 | No float in the authoritative path | CI grep gate over `core/` (excluding observers) finds 0 hits; terrain generation is integer, or fingerprint-tested on both targets | S2 |

## B. Determinism and persistence
| ID | Criterion | Measurement | Step |
|---|---|---|---|
| B-1 | Replay determinism | Same seed and rules give identical canonical digests every 1,000 ticks over 10 sim-years, on 3 compilers (g++, clang, xtensa-gcc) | S0/S8 |
| B-2 | Save/restore continuity | Restore at random ticks (100 points) and continue; the digest equals the uninterrupted run | S2 |
| B-3 | Legacy compatibility | Every v1 fixture plus a read-only copy of the owner's world loads and continues under legacy rules, with the golden digest unchanged | S2/S3 |
| B-4 | Migration | v1 → v2 migration of every fixture validates against the JSON schema and round-trips | S2 |
| B-5 | Acceleration invariance | Research and ecology outcome distributions at cadence 60 vs 43,200: two-sample KS p > 0.05 over 32 seeds | S6 |

## C. No-steering compliance (owner rules)
| ID | Criterion | Measurement | Step |
|---|---|---|---|
| C-1 | No population-dependent rate | Static review plus test: per-pair conception probability is independent of world population (P0-1 harness, ratio births(1000 pairs)/births(50 pairs) ≥ 15) | S5 |
| C-2 | No lifetime cap | P0-2: births continue with history > any capacity; 1,000-y host run without capacity_stop | S4 |
| C-3 | No fixed maximum age | P0-5: the death-age distribution has no point mass; survival to age a > 0 for every representable a | S5 |
| C-4 | Mortals can advance | P0-4 passes; in 32 seeds × 500 y, ≥1 technique is discovered by a mortal in every seed where mortals survive > 50 y (reported, not gated on outcome) | S6 |
| C-5 | Fair ordering | Slot-index survival advantage: χ² p > 0.05 | S5 |
| C-6 | No guaranteed survival | Extinction is possible: at least one seed in a deliberately harsh-terrain set goes extinct | S5–S7 |

## D. Device (Elecrow ESP32-S3 N4R8)
| ID | Criterion | Measurement | Step |
|---|---|---|---|
| D-1 | Tick time | p99 ≤ 25% of the per-tick budget at the selected speed; achieved ≥ 95% of 12 t/s at 4,096 living | S8 |
| D-2 | Save stall | No sim/UI stall > 100 ms caused by saving (async), or a full blocking save ≤ 1.0 s | S8 |
| D-3 | Memory | Over 72 h: PSRAM free ≥ 2 MB, internal heap min ≥ 96 KB, stack high-water ≥ 16 KB, no monotone decline in heap min | S8 |
| D-4 | Power loss | 200 random power cuts during writes give 200 successful restores to the newest verified slot; 0 corrupted-and-accepted | S8 |
| D-5 | SD full and removal | Full card gives a visible pause and 0 history overwrite; removal gives a latched fault and a UI alert; reinsertion resumes | S8 |
| D-6 | Timer wrap | Simulated `esp_timer` at 2^40 µs gives a correct autosave cadence (64-bit path verified at `integrated_sd.cpp:75`) | S8 |
| D-7 | Host/device equality | Device digests equal host digests for 5 seeds × 100,000 ticks | S8 |
| D-8 | Soak | 72 h continuous at 12 t/s with a mature population: 0 faults, ≥ 4,300 verified autosaves | S9 |
| D-9 | Firmware budget | App ≤ 2.0 MB of a 3 MB partition | S8 |

## E. Process
| ID | Criterion | Measurement | Step |
|---|---|---|---|
| E-1 | CI | Every PR runs the unit tests, P0 regressions, golden digests and sanitizer builds; the main branch must be green | S0 |
| E-2 | Traceability | Every row in `traceability_matrix.csv` has status Verified (or is owner-deferred) with linked test and evidence | S9 |
| E-3 | Documentation | The schema, rules manifest and migration guide match the code (doc-test: JSON export validates) | S9 |
