# Unified authoritative data schema: PocketGenesis World v2 (proposed)

Status: a proposal for owner approval. It changes nothing in the repo. It consolidates the state that today is spread across `World` (`core/world.hpp`), `integrated::State` (`core/integrated_world.hpp:21-52`) and ~40 `#ifdef`-selected fields into **one** schema. Every adopted mechanic becomes a registered component, and its presence is recorded in a **Rules Manifest** that is stored in every checkpoint. The machine-readable form is `pocketgenesis_world_v2.schema.json` (JSON Schema 2020-12) for the canonical JSON export; the binary on-device form is a sectioned little-endian encoding with identical fields.

## 1. Principles
1. **One schema and one binary.** Mechanics are switched by the Rules Manifest at world creation and are then immutable for that world, unless an explicit owner-approved migration changes them. Compile-time macros remain only for platform (host or device), capacity class, and lab-only instrumentation that never writes saves.
2. **Every authoritative field is serialized explicitly** (no raw structs or padding). Every field has a type, a range and a validator. **Decoding validates everything before admission** (this fixes P0-7).
3. **Rules identity is data.** `rules_id` plus `feature_bits` plus `params_digest` must match the running engine, or the engine must hold an executable legacy rule set for that identity. Otherwise the save is refused (this fixes P0-8).
4. **Identity is not storage.** Citizen IDs are monotone `u64`, independent of array capacity. History is append-only on SD, and only a bounded resident window is kept in RAM (this fixes P0-2).
5. **Derived values are never stored**, or are stored only with a digest check: life stage, season, biome (derived from elevation and moisture), weather cache.
6. **Canonical digest.** `xxh64` over the canonical encoding of the authoritative sections, excluding metadata (UUID, UTC, device, generation). This digest is the replay-equality oracle (DIV-1).

## 2. Container
| Field | Type | Range and validation |
|---|---|---|
| magic | u32 | `0x32574750` ("PGW2"). The legacy readers `PGCI` (0x49434750) and `PGCP` stay supported |
| container_version | u16 | 2 |
| section_count | u16 | 1..64 |
| sections[] | {id u16, version u16, length u32, payload, crc32 u32} | ids unique and ascending; length ≤ remaining; per-section CRC |
| file_crc32 | u32 | over all preceding bytes |
| (optional) file_xxh64 | u64 | stronger integrity for the archive |

Section ids: 1 Header, 2 RulesManifest, 3 Rng, 4 Terrain, 5 TileStocks, 6 Hydrology, 7 Minerals, 8 Weather, 9 Wildlife, 10 Fish, 11 Founders, 12 Pixels, 13 Pregnancies, 14 Knowledge, 15 Sites, 16 Stores, 17 Farms, 18 Livestock, 19 Ledgers, 20 HistoryIndex, 21 EventCursor, 22 Observation (non-authoritative; excluded from the digest). Unknown section ids are a hard error unless they are flagged optional-metadata.

## 3. Header and rules identity
| Field | Type | Range and validation |
|---|---|---|
| world_uuid | bytes[16] | non-zero; equals the identity manifest |
| founding_seed | u64 | the **accepted** seed (world_admission); recorded at creation, never regenerated |
| requested_seed | u64 | the hardware-entropy seed requested on device (P0-3) |
| admission_attempts | u8 | 1..`world_admission::max_attempts` |
| tick | u64 | < 2^63; monotone across generations |
| generation | u64 | strictly increasing per save |
| ticks_per_year | u32 | 43,200 (immutable law; validator equality) |
| width, height | u16 | 100, 60 (immutable) |
| capacity_class | u8 | 0 = device-standard, 1 = device-large, 2 = lab. **Never** a biological limit |
| created_utc, device_id | metadata | excluded from the digest |
| rules_id | u32 | registered rule-set id (legacy 1..15 = today's PGCI rules; 100+ = v2) |
| feature_bits | u128 | one bit per adopted mechanic (table §8); must be a subset of the supported set for `rules_id` |
| params_digest | u64 | xxh64 of the compiled parameter tables; must equal the engine's digest for `rules_id` |
| terrain_fingerprint | u64 | FNV-1a over the terrain section (`terrain_probe::fingerprint`); must match on load |

## 4. Global world state
| Component | Fields (type, range) | Validation |
|---|---|---|
| Rng | `streams[k]` u64 for stable ids 0 terrain, 1 traits, 2 environment, 3 decisions, 4 reproduction, 5 research, 6 health_events, 7 immunity_traits, 8 disease_events, 9 parental_health_events, then v2 additions 10 ordering, 11 ecology, 12 knowledge, 13 events | count = registered count for `rules_id`; ids are append-only and never renumbered |
| Terrain (immutable) | per cell: elevation u8, moisture u8, biome enum{lowland 0, grassland 1, forest 2, dryland 3, highland 4} | **biome == classify(elevation, moisture)**; fingerprint match (closes P0-7) |
| TileStocks | per cell: food u16, wood u16, water u16, stone u16; v2 adds forage u16 (wildlife, rooted) separate from human food | ≤ the biome cap plus transferred stock (cap as in terrain_renewal) |
| Hydrology | downstream u16 (0..5999, or 0xFFFF = sink), area u32, runoff u16 | downstream chain acyclic; area consistent (hydrology::valid) |
| Minerals | deposits[k]: kind enum, remaining u32, discovered bool, tile u16 | kind < kind_count; remaining ≤ initial |
| Weather | none (derived from seed and tick; `regional_weather::Cache`) | — |
| Wildlife | per cell × species: count u16, condition u8 0..100, age-class counts (if adopted); meat u16 | conservation: `initial + births == living + deaths + captures` (integrated_world.hpp:129-132) |
| Fish | per cell: habitat bool, fish u16, forage u16; ledgers u64 | habitat == hydrology::wet |
| Ledgers | food/water/meat/material created, consumed, spoiled, transferred (u64) | every conservation identity checked at save |

## 5. Entities
### 5.1 Pixel (mortal) and Founder (immortal; id 1, 2)
| Component | Field | Type | Range and validation |
|---|---|---|---|
| Identity | id | u64 | founders 1, 2; Pixels ≥3, unique, < next_pixel_id |
| | parent1, parent2 | u64 | founders: 0; Pixels: each in {1, 2} ∪ [3, id); parent1 ≠ parent2 |
| | gestational_parent | u64 | ∈ {parent1, parent2} (fixes D11; the sex/gestation model is an owner decision) |
| | birth_tick | u64 | ≤ tick; Pixels > 0 |
| | guardian_id, guardian_since | u64 | 0, or a living/archived id; since ≤ tick |
| Position | x, y | u16 | x < 100, y < 60; walkable cell |
| Personality | traits[6] | u8 | 0..100 |
| Capabilities | endurance, perception, constitution, strength, intelligence | u8 | 0..100 (birth potential; never mutated) |
| | parental_aptitude[5] | i8 | −10..10 |
| | childhood_meals | u16 | 0..65535 (saturating) |
| Needs | energy_reserve | u16 | 0..max(age) (v2 energy balance, calibration S3) |
| | hydration | u16 | 0..max(age) |
| | hunger, thirst | u8 | 0..100 (derived from reserve in v2; stored for legacy rules) |
| | fatigue, rest_intent | u8 | 0..100, 0..1 |
| Health | health | u8 | founders 1..100; living Pixels 1..100 |
| | food_exposure, water_exposure, recovery_ticks | u16, u16, u8 | < 6000, < 600, < 12 (deprivation contract) |
| | diseases[2] {illness u16, immunity u16, resistance u8} | | resistance 0..100; illness ≤ disease max |
| | injury {severity u8, until_tick u64} | | v2 occupational/predation injuries |
| Reproduction | drive | u8 | 0..100 |
| | postpartum_until | u64 | ≤ tick + 3 y |
| | partner_id | u64 | 0 or living adult (v2, relationships) |
| Knowledge | known | bitset[tech_count ≤ 256] | each bit must have its prerequisites; founders keep theirs |
| | proficiency[k] | u8 | 0..100 for known techs (v2) |
| | skills | skill_book entries {skill u8, xp u16, rank u8} ≤ 16 | rank from xp |
| Work | purpose/career | enum | v2 career enum, chosen from demand (career_policy) |
| | action | enum Action | only actions supported by `rules_id` |
| | task {kind u8, target u32, reserved_tick u64} | | one reservation per actor per tick (BLD-04) |
| Memory | remembered_food, remembered_water | u16 | 0 = unknown, else tile + 1 ≤ 6000 |
| Inventory | carried_food, carried_water | u8 | ≤ capacity 2 / 1 |
| | food_until | u64 | spoilage tick |
| **Removed in v2** | lifespan_years | u8 | v1 only (60..80). The v1→v2 migration drops it (see §7) |

### 5.2 Pregnancy
`{id u64, gestational_parent u64, other_parent u64, conceived_tick u64, due_tick u64}`. Validation: both parents are living at the time of save (the other parent may die without loss in v2), due_tick > tick, and `due − conceived` is within gestation bounds.

### 5.3 Site / Building (dynamic registry, fixes D16)
`{site_id u32 monotone, kind enum, tile u16, stage enum{planned, building, complete, damaged, abandoned, ruin}, owner_pixel_id u64, builders[≤4] u64, work u16, required u16, started u64, finished u64, last_work u64, condition u8 0..100, residents[≤beds] u64, tool_ids[]}`. Validation: work ≤ required; ticks ≤ tick; residents living; capacity ≤ blueprint.

### 5.4 Knowledge (world-level)
`first[tech] {tick u64, pixel_id u64}`, `lost[tech] {tick u64}` (v2), counters `attempts, successes, failures, abandoned` (u64; the identity attempts = successes + failures + abandoned + active must hold).

### 5.5 History (append-only, on SD)
- **DeathRecord** `{pixel snapshot (Identity + Personality + Capabilities + Knowledge summary), death_tick u64, cause enum{starvation 1, dehydration 2, old_age 3, childbirth 4, disease 5, parental_childbirth 6, injury 7, predation 8, exposure 9, departure 10}}`.
- **Event** `{event_id u64 monotone, tick u64, kind u16, actors[≤4] u64, tile u16, payload[≤16] bytes}`.
- Segments of ≤ 4,096 records with a per-segment CRC, indexed by a HistoryIndex section (first id, count, file id, xxh64). Reuse `storage/history_segment.hpp`, `disk_history_index.hpp` and `integrated_archive_retirement.hpp`.

## 6. Versioning
- **container_version**: framing only.
- **section version**: field layout of one section. A reader supports [min, current]. Upgrades are pure functions `decode_vN → upgrade → vN+1`.
- **rules_id**: the behavioural law set. The engine keeps a table `rules_id → (feature_bits, params_digest, step function)`. **Legacy rules 1..15 stay executable**, so the owner's existing world continues under its own laws until the owner approves a rules migration.

## 7. Migration (v1 PGCI → v2 PGW2)
1. Read v1 with the current strict decoder, then apply the new range validation. Refuse on any failure. Never auto-create.
2. Map fields one-to-one into the sections. The constant section for terrain is checked against the fingerprint.
3. `lifespan_years` is **dropped only if** the owner approves moving the world to rules v2 mortality. Otherwise rules_id stays legacy and the field is kept in a legacy extension section.
4. Founder-only `known[2]` maps to the founders' Knowledge components. Pixels start empty, which is exact because v1 Pixels could not know anything.
5. Resident archive records are copied into history segment 0; the resident window is rebuilt.
6. The result is written to the **alternate slot** with readback and digest verification, and the v1 file is retained as an immutable backup. A round-trip test is required for every committed v1 fixture and for a copy of the owner's test world, read-only and without touching the device.

## 8. Rules Manifest feature bits (initial assignment)
0 housing, 1 agriculture, 2 irrigation, 3 multi_field, 4 crop_loss, 5 livestock, 6 soil_fertility, 7 manure, 8 fatigue, 9 reproductive_drive (these are today's default **D**). 10 infant_care, 11 shelter_condition, 12 building_upkeep, 13 housing_occupancy, 14 stone_tool_benefit, 15 realistic_gestation (today's **B**, civilization beta). 16+ are assigned per adopted mechanic in plan.md §4 (e.g. 16 deprivation_clock, 17 rooted_forage, 18 wildlife_condition, 19 wildlife_breeding, 20 habitat_ecology, 21 inherited_capabilities, 22 resource_memory, 23 portable_supplies, 24 food_batches, 25 daily_subsistence, 26 senescence_hazard, 27 per_pair_conception, 28 per_pixel_knowledge, 29 dynamic_sites, 30 event_log). Bits are append-only and never reused.
