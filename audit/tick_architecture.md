# Tick architecture (consolidated): R1 legacy, as-built, and R2 proposed

## 1. R1 order as built (read from code at 9db4328)
Call chain: `integrated_world::step_impl` → `livestock::step_with_renewal` → `multi_field::step_with_renewal` → `storage::step_with_policies` → `construction::step_with_policy` → `detail::step_world_observed` (`core/simulation.hpp`).

1. Shelter sync (housing).
2. Food batch / reserve-goal hooks (probe builds only).
3. **Survival actions.** Founders act first, then `assist_founder`, then descendants in **slot order**, with infants following their parents (simulation.hpp). Then `advance_clock`.
4. Diseases → mortality → lifecycle (conception, birth) → terrain renewal every 60 ticks.
5. Construction advance **or** discovery advance; they are mutually exclusive in one tick.
6. Reserve deposit (founders only) and spoilage.
7. Agriculture work → irrigation transfer → soil recovery.
8. mark_development → livestock handler work → manure work.
9. Livestock pulse → wildlife advance → crop loss → freshwater pulse.
10. Exceptional falls → shelter sync → roles → housing reconcile.

Determinism is mostly good. `rg -w "float|double" core/` finds exactly one float use in core: **terrain generation** (`core/terrain_probe.hpp:24,38-39`, FastNoiseLite `GetNoise(float)` quantized to u8). The tick path is integer-only, and there are 10 SplitMix64 streams. Terrain is stored in the checkpoint and fingerprinted, so loading is unaffected. **New-world generation from the same seed could still differ between the x86 host and the Xtensa device** if float rounding differs at a quantization boundary. This is unverified, so R2 either replaces the generator with integer value-noise or records and checks the fingerprint per seed in CI on both targets.

These are **the biases that R2 removes, and each one is a steering artefact rather than a natural cause:**
- B1 Founders act first and slot order is fixed, so low slots always have first claim on scarce food and water (D13).
- B2 One world-wide conception opportunity per 600 ticks (P0-1).
- B3 Construction and discovery are exclusive per tick, so a world cannot research while building.
- B4 Renewal and research cadences are expressed in ticks of the *engine*, so changing acceleration (cadence 60 vs 43,200) changes outcomes (C12).
- B5 Many probe hooks consume shared streams, which changes all later draws when a mechanic is toggled. Domain-separated hashing already fixes this for natural-balance mortality.

**R1 is preserved verbatim as `rules_id 1..15`** so that existing saves, including the owner's test world, continue to execute under their own laws.

## 2. R2 proposed phase order (one tick = 12.175 simulated minutes)
| # | Phase | Reads | Writes | RNG stream | Notes |
|---|---|---|---|---|---|
| 0 | Clock and environment | tick, seed | weather cache, season | environment (derived, pure function of seed and tick) | regional_weather is already deterministic per tile and day |
| 1 | Perceive and decide | world snapshot at the start of the tick | intents only | decisions, keyed `hash(seed, tick, pixel_id)` | **All actors decide against the same snapshot** (double-buffered). Order-independent |
| 2 | Resolve contention | intents | claims | ordering, a per-tick random permutation of claimants per resource | Fair: removes B1. Founders are ordinary claimants |
| 3 | Act / move / work | claims | positions, stocks, site work, teaching | — | Multiple concurrent work kinds (removes B3) |
| 4 | Physiology | intake, activity, temperature | energy reserve, hydration, exposure, health | — | Calibrated per calibration.md S3–S5 |
| 5 | Health events | state | diseases, injuries | health_events, disease_events, immunity_traits | Counter-based keyed draws: `hash(stream_seed, pixel_id, tick)` |
| 6 | Mortality | health, age, causes | deaths, history events | counter-based `hash(seed, domain, id, age_day)` | No caps, no pre-rolled age (P0-5) |
| 7 | Reproduction | eligible pairs | pregnancies, births | reproduction, keyed per pair | Per-pair hazard (P0-1), postpartum infecundity |
| 8 | Knowledge | co-presence, free time | proficiency, discovery, loss | knowledge, keyed per pixel | Biological-time rate (removes B4) |
| 9 | Ecology | stocks, wildlife, fish | renewal, forage, breeding, predation | ecology, keyed per tile/day | Daily sub-phase: when `tick % 118` matches the tile's daily phase. Fixed in biological time |
| 10 | Structures | sites | upkeep, decay, occupancy | — | Dynamic registry |
| 11 | Commit | — | ledgers, conservation checks (debug), event log append | — | Invariants are checked in host debug and in the device sampling build |

### Determinism rules
1. **Integer and fixed-point only** in authoritative state and phases 0–11, plus world generation. Use Q16.16 for rates that need fractions (for example a fecundability of 0.0478 is 3,133/65,536). Probabilities are ppb (`u32` of 1e9) as in natural_balance_mortality. `float`/`double` are allowed only in observers, the UI and offline analysis. CI enforces this with a grep gate over `core/` plus `-ffp-contract=off` on host and device.
2. **Keyed (counter-based) RNG for everything new:** `draw = splitmix64(stream_seed ^ mix(domain_id, entity_id, tick))`. Adding or removing a mechanic never shifts other draws. The legacy sequential streams remain for R1.
3. **Iteration order** is by stable `pixel_id`, never slot index, and the contention permutation is seeded per tick.
4. **No wall-clock time** enters the simulation. Acceleration only changes how many ticks run per real second (FULL_PROJECT_HANDOFF.md §2).
5. **No unordered containers or pointer-ordered iteration** in core.

### Host/device sharing
- The `core/` headers are compiled by both host g++/clang and the Elecrow ESP-IDF toolchain (xtensa-esp32s3 gcc). The device app includes the same headers (`benchmarks/elecrow/src/integrated_sd.cpp`, `benchmarks/elecrow/platformio.ini`). R2 keeps this.
- One `RulesManifest` and one `params` table are compiled into both builds. `params_digest` is checked at load.
- **Equality oracle (DIV-1):** the host runs N ticks from a seed and emits a canonical digest per 1,000 ticks. The device build runs the same seed in a test firmware and prints the digests over serial, and CI compares them. Until this runs on the physical board, host/device equality is **unverified**.
- Platform-variable items (endianness, `size_t`, struct padding) are eliminated by explicit little-endian field encoding, which the codec already uses (checkpoint_codec), and `static_assert` on every on-wire width.

## 3. Performance envelope (measured on host, x86-64 -O2, this review)
- Device profile (256 Pixels): p50 3.5 µs/tick at 0–31 living rising to 23.0 µs at 224–255; p99 108–142 µs; max ≤ 457 µs (`evidence/bench_device_seed1_45y.txt`).
- 4,096 profile: p50 69.5 µs at 480–511 living; max 3,170 µs (`evidence/bench_4096_seed3_120y.txt`).
- The ESP32-S3 at 240 MHz is estimated at 30–80× slower per tick for this integer, branchy workload (**estimate, unmeasured**). That gives roughly 0.7–1.8 ms/tick at 256 living, which is well inside a real-time budget (at 1× real time a tick is due every 730 s). See elecrow_budgets.md.
