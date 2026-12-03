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

Elecrow and website use a consistent pixel-art vocabulary with distinct visual identities for each implemented building/structure type (for example huts, houses, farms, wells, stores, workshops, mines, libraries, hospitals, factories, military bases, energy infrastructure). Roads, bridges and railways have distinct visual representations when implemented. Present actual construction, upgrades, abandonment, condition and ruins; do not fabricate buildings, workers or settlement size. Villages, towns, cities and metropolises emerge from actual growth. People and buildings are visible; wildlife remains tracked statistically without individual wildlife dots on the default map.

Acceptance: authoritative structure ID, type, location, footprint and status map to a tested visual identity shared by device and website; different implemented types are recognizable, including on the physical device; selected structures show actual condition, workers, capacity, outputs and history where supported. Rendering cannot change world state/RNG. Measure memory and frame time. No new art assets or unimplemented structure types are implied by this contract.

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
