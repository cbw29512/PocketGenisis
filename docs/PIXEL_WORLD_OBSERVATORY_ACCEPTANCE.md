# Owner-confirmed Pixel scale, structure presentation and historical observatory acceptance

Confirmed December 3, 2026. This supplements MVP.md, OBS-01–06, the existing capability/attribute contracts, and the public observatory contract. It is a requirements change, not an implementation or certification claim.

## A. Statistical domains

- Mortal Pixel attributes, skills, personality and health/needs use a 0–100 presentation and normalized capability scale. Ordinary individual action checks primarily use d100 (100 equiprobable faces).
- World-level events and technology research use d1000 (1000 equiprobable faces).
- A normalized score is not automatically a probability. Each consequential check defines its actual eligibility, denominator, threshold, modifiers and rounding. Do not convert exceptional individual hazards or existing explicitly qualified finer-resolution rules blindly; reconcile them against the owner requirement before changing RNG, cadence or balance.
- Existing internal birth aptitude rolls, age scaling and other representations must be reconciled with the authoritative 0–100 Pixel scale; do not display raw 3–18 values as the primary Pixel stats. Do not invent a mapping or add a second independent attribute system.
- Preserve sub-percent technology modifiers in integer fixed-point state until the documented roll boundary; report the actual effective threshold, denominator, opportunities and outcomes. Do not claim a fractional effect changes a discrete roll if it rounds away.
- Watchers remain immortal, statless and excluded from mortal research.
- Physical stocks, ages, population, lifetime totals and IDs retain their natural units and are not bounded to 100 or 1000.

Acceptance: test endpoints, explicit d100/d1000 faces, normalized field bounds, lossless export, absent Watcher stats, deterministic replay, and evidence agreement with actual roll thresholds.

## B. Structure and settlement presentation

Elecrow and website use a consistent pixel-art vocabulary with distinct visual identities for each implemented building/structure type. The current integrated construction catalog contains campfire, shelter/hut, food store, prepared field, irrigation channel and livestock enclosure; additional hut/field slots reuse their archetype. Current renderer work gives each type a unique 8x8 silhouette/palette and displays real building progress, completion and abandoned/ruin state. Tile inspection exposes the blueprint name, stage, actual work, and shelter condition/bed occupancy where supported. The device map still shows the full world at once; buildings are drawn beneath the single-pixel residents.

Houses, wells as separate construction types, workshops, mines, libraries, hospitals, factories, military bases, energy infrastructure, monuments, roads, bridges and railways are not yet present as corresponding authoritative construction/transport records in this catalog. They remain future visual requirements, not objects to fake with placeholder sprites. Add each only after its engine state, location/footprint, lifecycle and actual effects/connectivity are defined and tested. Village, town, city and metropolis presentation must emerge from actual structures and settlement/infrastructure state, not labels inferred from population alone. People and implemented buildings are visible; wildlife remains tracked statistically without individual wildlife dots on the default map.

Acceptance: authoritative structure identity/type/location/footprint/status map to a tested visual identity shared by device and website; different implemented types are recognizable on the physical device; selected structures show actual condition, workers, capacity, outputs and history where supported. Building progress, complete and abandoned renderings are deterministic and consume no RNG. Rendering cannot change world state. Measure memory and frame time. No new art assets or unimplemented structure types are implied by this contract.

## C. Lifetime and world evidence

The official Elecrow alone authors its world. NucBox may run separate laboratory worlds and relay/cache/archive official telemetry; it never advances or controls the official world. The website is read-only and must preserve meaningful history, including setbacks and deceased Pixels.

- Stable world, Pixel, structure, technology and event identities; versioned tick/generation provenance, units, denominators, coverage and actual source events.
- Pixel profiles: name, age, life/death and cause, normalized stats and skills, personality, family/genealogy, careers and training, work/output, knowledge/discoveries, successes/failures, health, achievements and meaningful lifetime chronology.
- World: population, age and cause-specific mortality, resource stocks/flows, wildlife/fish/species and extinction, weather/climate, temporary events and expiration, economy, structures/settlements, labor, technology, culture and conflicts where implemented.
- Home highlights (Pixel of the Year, oldest living Pixel, most technologies discovered), Alive & Thrive, Deceased, Hall of Fame and historical chronicle. Keep definitions and ties explicit; no fabricated achievements. Preserve all historical profiles after death.
- Use durable significant events, cumulative counters and periodic tick-boundary snapshots rather than unbounded per-tick copies. Every meaningful action is attributable through event records or cumulative evidence; optional detailed lab traces are separate. Do not lose meaningful history when resident slots are reused. Unsupported metrics are unavailable, not invented zeroes.
- Validate checkpoint identity, duplicate delivery, missing intervals, stale/offline status, rollback and exact reconciliation. Device must continue independently if relay or website is offline.

Acceptance: verify end-to-end actual engine event → durable archive → read-only projection → individual/structure/world UI, including death, restart, compaction, missed delivery and duplicate delivery. Compare observer-on/off deterministic engine state and measure CPU, RAM, SD writes and relay load. Neither a fixture nor a website demo qualifies live coverage.

Implementation remains open until each affected requirement is traced to code, tests, persistence and actual evidence.

## D. Elecrow one-pixel status map (owner-approved 2026-12-03)

See [PIXEL_STATUS_RENDERING_CONTRACT.md](PIXEL_STATUS_RENDERING_CONTRACT.md). The fixed 800x480 Elecrow shows the full 100x60 world at once: 8x8 screen pixels per world tile, no zoom or pan. Each living Pixel is one screen pixel, deterministically assigned a unique subpixel slot inside its current tile. Each tile can display at most 64 individuals; higher occupancy is reported honestly in tile inspection and never caps or alters the simulation population.

Status colors derive only from existing health/needs/disease/fatigue state: green healthy, orange hungry, blue dehydrated, yellow sick, purple exhausted, teal recovering, red critical. Critical uses existing full-deprivation health-loss boundary or health<=20 visual warning; it is not a new simulation rule. The primary color follows deterministic priority; inspection lists all simultaneous conditions. Founder identity does not override status color. Do not add an injury color until an actual independent injury state exists. Dead Pixels disappear from the living map but remain archived.

Implemented structures are drawn with distinct 8x8 pixel-art identities: campfire, shelter/hut, food store, prepared field, irrigation channel and livestock enclosure. Active work shows scaffold accents and an eight-pixel bar from actual work; complete structures use their type palette; abandoned work uses deterministic broken art. Tile inspection exposes the actual structure name, stage and work, plus shelter condition/bed occupancy where the compiled profile supports it. The current catalog is one-tile construction; larger monuments, multi-tile footprints, roads, bridges and railways remain unimplemented and must not be faked. People draw as single status pixels over terrain and structures. Wildlife dots stay hidden. Elecrow is authoritative; the read-only website must share status/structure semantics once its publisher and UI are implemented.

Acceptance: distinct RGB565 Pixel palette; exact threshold/priority tests; all-condition inspection; deterministic collision-free slots up to 64/tile; explicit overflow count; distinct construction masks/colors; stage/progress and ruin tests; no world/RNG/checkpoint mutation; observer-on/off replay parity; touch selection; physical display performance and dense-settlement validation. Host regressions and the Elecrow smoke build are pending. Physical screen/touch validation, future structure types/footprints and the full website publisher/UI remain open; PG-G7 stays open.
