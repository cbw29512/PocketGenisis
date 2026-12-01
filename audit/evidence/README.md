# Evidence index

All runs are host x86-64 (g++, C++17) against `9db43283d510a1265550cf00df649ed9dd08d238` unless noted. Times are America/New_York, 2026-11-30.

| File | What it shows |
|---|---|
| `p0_run_all_9db4328.log` | `p0_repro/run_all.sh` at HEAD. All 10 harness checks fail (run_all exit=10), i.e. every P0 reproduces |
| `p0_fix_validation_biome.log` | The same harnesses against a scratch copy with the biome check (`p0_repro/p0_07_scratch_fix.diff`). p0_07 (restore and decode) and p0_07b (**100,000 fuzz cases, 3,372 accepted / 96,628 rejected, 0 sanitizer reports**) PASS. The 7 other checks still fail as expected (exit 7) |
| `bench_device_seed1_45y.txt` | Default/device profile tick cost by living band, plus checkpoint encode size and time |
| `bench_4096_seed3_120y.txt` | The same for 4,096 capacity |
| `sizes_*.txt` | `sizeof` of State and its components for the D, B and T profiles |
| `d2_seed10_device_240y.csv/.err` | Device-profile run to `capacity_stop` at 224.4 y (P0-2 in the field) |
| `phase1_device_32seeds_summary.txt` | Phase-1 32-seed × 500 y device suite (all capacity_stop; deaths: 60.3% starvation, 39.3% dehydration, 50.5% under age 2; wildlife extinct in 7) |
| `phase1_4096_summary.txt`, `phase1_normal_summary.txt`, `phase1_naturalbalance_7seeds_summary.txt` | The other phase-1 suites |
| `phase1_test_results.txt` | Phase-1 host test run (161/161 PASS) |
| `macro_inventory.tsv` | All 93 `PG_*` macros with core, test, profile, env and lab usage counts |
| `profile_membership.txt`, `tests_by_header.txt` | Header membership per runtime profile (via `g++ -MM`) and tests per header |

No binary log exceeds 5 MB. The largest file is `d2_seed10_device_240y.csv` at 296 KB.
