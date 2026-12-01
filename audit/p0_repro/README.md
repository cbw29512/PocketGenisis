# P0 reproduction and regression harnesses

These harnesses live **outside** the repository. They compile against an unmodified checkout (`-I$REPO -I$REPO/core`). Each one prints `EXPECTED`, `ACTUAL` and `RESULT` lines and returns:

- `0` when the behaviour is fixed.
- `1` when the defect is reproduced.
- `2` when there is a setup error.

At the audited revision, every P0 harness **fails on purpose**. After the matching remediation step lands, the harness must pass, and it should then move into `tests/` as a permanent regression test. Each harness targets the HEAD API, so port it together with its fix when the API changes.

Audited revision: `9db43283d510a1265550cf00df649ed9dd08d238` (`experiment/natural-balance-lab`). Toolchain: g++ 14.2.0 (Debian), x86-64, C++17. Sanitizers: `-fsanitize=address,undefined -fno-sanitize-recover=undefined`.

```bash
git clone -b experiment/natural-balance-lab https://github.com/cbw29512/PocketGenisis
git -C PocketGenisis checkout 9db43283d510a1265550cf00df649ed9dd08d238
./run_all.sh /path/to/PocketGenisis 3000     # second arg = fuzz cases
# exit status = number of harnesses still failing (10 at 9db4328)
```

| # | Defect (audit ID) | Harness | Fixture / inputs | Expected (fixed) | Actual at 9db4328 |
|---|---|---|---|---|---|
| P0-1 | World-wide single-pair conception lottery (D1). `core/lifecycle.hpp:35-97`, `reproductive_drive.hpp:46-51` | `p0_01_birth_ceiling.cpp` (disposable 4096 profile) | Seed 11. 50 vs 1,000 healthy, fed, motivated adult pairs at age 25, tiles stocked with food/water 200. One year of 600-tick opportunities | 1,000 pairs give ≥5× the conceptions of 50 pairs | **50 pairs → 34/yr; 1,000 pairs → 10/yr (ratio 0.29).** The ceiling is 72 opportunities × ≤45% ≈ 32/yr world-wide |
| P0-2 | Lifetime record cap 512 on device (D2). `world.hpp:134-139`, `lifecycle.hpp:43`, `population.hpp:150-152` | `p0_02_lifetime_cap.cpp` (default persistable profile) | Seed 21. 5 healthy co-located pairs plus 502 archived deaths | Dead history does not consume birth capacity (>0 conceptions) | **0 conceptions.** End-to-end: `lab-world` seed 10 (default profile) stops `capacity_stop` at tick 9,692,400 (224.4 y) with 13 living and `history_remaining=0` (`evidence/d2_seed10_device_240y.csv`) |
| P0-3 | Fixed device seeds 42/43 (D3). `integrated_sd.cpp:178`, `genesis_trial.cpp:61` | `p0_03_fixed_device_seed.py` (static, because firmware cannot run on the host) | Elecrow sources | No literal seed; seed derived from `esp_fill_random`, persisted and displayed | **Literal `create(42)` and `create(43)`.** Entropy is used only for the UUID |
| P0-4 | Only founders can hold knowledge, experiment or build (D4). `discovery.hpp:63,103-160`, `construction.hpp:184-232` | `p0_04_founders_only_knowledge.cpp` | Seed 31. Founders injured (health 10). One curious adult Pixel on a tile with 500 wood/stone/food. One year at probe cadence | The mortal Pixel starts research or construction | **0 research starts, 0 by mortals, 0 builds by mortals.** `known` has 2 holders |
| P0-5 | Pre-rolled 60–80 lifespan, enforced as an invariant (D5). `lifecycle.hpp:137-139`, `mortality.hpp:44`, `population.hpp:159` | `p0_05_prerolled_lifespan.cpp` | Seed 51. Two identical 70-year-old Pixels with `lifespan_years` 70 and 71, plus a validator probe with 95 | No death decided at birth; ages >80 representable | **The lifespan-70 Pixel dies in 1000/1000 trials and the lifespan-71 Pixel never does. The validator rejects 95** |
| P0-6 | The full-feature genesis-trial profile cannot be saved (D6). `platformio.ini:187-256` vs `integrated_checkpoint.hpp:1-70` | `p0_06_trial_profile_not_persistable.sh` | All 53 trial `-D` flags with the checkpoint codec; 600 ticks, encode→decode→encode | Compiles and round-trips byte-identically | **Rejected by 34 `#error` hits (17 distinct guards)** |
| P0-7 | A CRC-valid checkpoint with an out-of-range biome is admitted and then read out of bounds (D7, promoted to P0). `integrated_ecology_fields.hpp:24`, `terrain_renewal.hpp:42/77/94/99`, `integrated_world.hpp:64-136` | `p0_07_checkpoint_biome_oob.cpp` (`--step` to trigger), `p0_07b_checkpoint_fuzz.cpp` | Seed 5, 600 ticks. Tile-0 biome = 0xFF, CRC repaired. Fuzz: seed 5 at 20,000 ticks, 3,000 cases × 1–8 byte mutations, RNG 12345 | `restore()` and `decode()` reject the file; fuzz is sanitizer-clean | **Both accept it. `--step` reports UBSan `terrain_renewal.hpp:77:119 load of address … insufficient space for 'const struct Profile'`. Fuzz aborts with the same report** |
| P0-8 | **New:** rule-changing probes are not bound into the checkpoint rules identity. `integrated_checkpoint.hpp:89-123` | `p0_08_rules_identity.sh` (+ `.cpp`) | Seed 9, 43,200 ticks. Built with defaults and with `-DPG_WILDLIFE_BREEDING_PROBE`, then cross-loaded | Each build rejects the other's save | **Both write `layout=1 rules=1`, and wildlife after 1 year is 14,570 vs 50. Each build accepts the other's save** |

## Fix validation (the regression tests can go green)

I built a scratch copy of the tree (`git archive`, outside the repo, never committed) with a one-line terrain consistency check in `integrated::valid()`: `biome == classify(elevation, moisture)` for every cell. With that check:

- `p0_07` passes: restore and decode both reject the file.
- `p0_07b` passes: 100,000 fuzz cases are sanitizer-clean (`evidence/p0_fix_validation_biome.log`).

The other harnesses depend on rules-version changes (S4–S6 in `plan.md`), so they were not fix-validated in this review.

## Promotion into the repository (after owner approval)

- Move each `.cpp` into `tests/` as `p0_<name>_test.cpp`.
- In CI, mark the ones still failing as expected-fail. The host script then treats exit 1 as "known open" until the matching step lands.
- Make the fuzz harness a nightly CI job with 100k cases under ASan and UBSan.
