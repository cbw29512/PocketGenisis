# Public Pocket Genesis world observatory — publication contract
Status: approved direction from owner; implementation of public hosting and UI remains pending. The world should be observable as it progresses, not controlled by visitors.

## Separation of responsibilities
The existing simulation is the only authoritative writer. The NucBox lab/official runtime owns world state and historical events. A read-only publisher projects qualified world snapshots into versioned public data. Website and Elecrow observers consume projections, never mutate state or draw simulation RNG. Public traffic cannot reach the simulation command interface, host credentials or private filesystem. Publish only approved world data, not host metadata, secrets or private lab paths. No browser polling of raw local server files.

## Version 1 public data contract (planned JSON)
- Manifest: schema_version, world_id (persistent UUID), naming_version, rules_revision, tick, ticks_per_year, snapshot_id, published_at_utc, status (running/paused/stale/ended), qualified_history_scope. Tick is authoritative; wall-clock publication time is not simulated time.
- World summary: current/peak population, births, deaths by recorded cause, age cohorts, food/water inventory, species counts, discoveries, completed buildings and production. Use exact tick-aligned readings, explicit units, and null for unavailable metrics.
- Pixel: world_id, pixel_id (decimal string for exact uint64), display_name, namesake_parent_id, parent IDs, birth_tick, death_tick if known, current/last observed location, verified achievements. IDs never inferred from names. Founder status is separate from mortal longevity.
- Historical event: stable event identity, tick, category, actor IDs, source capability/technology ID, recorded outcome. Do not label failed experiments as discoveries; do not count repeated snapshots as new events.
- Hall of Fame: first discovery by technology, oldest living mortal, longest completed mortal lifespan, later qualified teacher/builder records. Records link to Pixel profiles; deceased Pixels remain visible. Ties follow stable ID; living age and completed lifespan are distinct.
- Time series: tick-keyed population, resource, species and economy metrics with bounded chart resolution. Historical ranges paginated/downsampled without deleting authoritative history.

## Initial website screens
World dashboard (year/date, population, resources, ecology and latest discoveries); living world map (actual coordinates, not simulated by the website); timeline; Hall of Fame; searchable Pixel biographies and family trees; technology tree with actual discoveries; historical graphs. Keep official world and experimental lab runs clearly labeled. Show stale/offline status and last published tick rather than fabricating live progress.

## Current available source evidence
Lab world.csv, world.pixels.csv (name_v1 and namesake_parent_id), world.events.csv (names and technology labels), world.hall.csv, world.ecology.csv, world.species.csv, world.services.csv, world.buildings.csv and world.land.csv. Hall CSV is snapshot evidence, not an event ledger. The registry reconstructs names from complete genealogy, including deaths; do not claim complete all-time history from a compacted archive. Use exact field names and verify tick alignment before publishing. Current world identity in lab is run-local; an official world UUID and durable publisher checkpoint are prerequisites.

## Delivery and qualification
Build a versioned export adapter first, then atomic publication to static/read-only endpoints or storage. Retain last valid generation on errors; reject partial CSV rows, mixed worlds/ticks, and inconsistent identity joins. Website must remain readable while NucBox is offline. Load tests must show observer traffic cannot slow or change simulation. No external hosting purchase, DNS change, public release or official world start authorized by this contract. Permanent history, name persistence across archival compaction, public data adapter, web UI and deployment still pending. Current implementation is host lab output only.
