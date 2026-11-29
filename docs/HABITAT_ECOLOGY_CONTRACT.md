# Habitat-specific ecology contract — design, 2026-11-29
Owner direction: per-tile ocean, river and land ecosystems with distinct statistics and natural balance. Extend aggregate ecology; no individual animal AI. No current world map, saved-state, or simulation-rule changes authorized by this design. Existing terrestrial geography is permanent after founding.

## Current source and constraints
core/terrain_probe.hpp has five terrestrial biomes (lowland, grassland, forest, dryland, highland). core/hydrology.hpp models downhill drainage, connected freshwater channels and terminal sinks, not a marine ocean. core/freshwater.hpp stores habitat, fish and forage (3 bytes/tile). core/wildlife.hpp stores seven terrestrial species counts plus meat (16 bytes/tile) and developed flag. Existing map is 100x60. Regional weather already uses 60 blocks of 10x10 tiles. Reuse all existing authoritative resource transactions; avoid duplicate land/aquatic stocks. No relabeling existing lowlands as ocean; new-world coastal geometry requires reviewed generation/navigation/schema and qualification before official founding. Existing worlds may not acquire ocean by a migration that rewrites geography.

## Logical schema (candidate; finalize encoding and units before code)
Static habitat descriptor: tile ID, existing land biome, water kind (none/river/lake/wetland/estuary/coastal marine/open marine), connection edges, depth or flow class, salinity class; derive descriptors where possible from authoritative persisted geography. A river can overlay a land tile; marine water is not walkable land. Dynamic state: producer/forage stock, bounded aggregate populations by eligible trophic group, aggregate deprivation/recruitment residual if justified, habitat condition. Use stable catalog IDs and explicit resource units (population counts or fixed-point biomass per group, never interchange without conversion). Shared seasonal/regional climate inputs; no extra duplicate weather or water balances. Marine saltwater is not freshwater for drinking. Surface fishing, navigation, boats, ports and later water treatment use qualified existing service primitives.

Habitat profiles (illustrative groups, not final species catalog):
- Plains: vegetation -> grazing animals/small herbivores -> predators.
- Forest: vegetation/understory -> browsers, omnivores, small mammals -> predators.
- Dryland: scarce vegetation/insects -> adapted small animals -> predators; lower water availability.
- Highland: sparse vegetation -> adapted grazers -> predators; altitude/season constraints.
- Freshwater river/lake: aquatic producers -> forage fish/invertebrates -> larger fish; flow, water level, connectivity and habitat quality affect recruitment.
- Wetland/estuary: mixed terrestrial/aquatic production; only groups tolerant of salinity may cross.
- Marine coastal/open ocean: plankton/primary production -> forage fish -> large fish/top predators; depth, light, nutrients, temperature and water quality as coarse parameters. Start with few trophic groups, expand only after device budget.
No mandatory population for every habitat; unsuitable habitats may contain zero animals.

## Deterministic update
Use one bounded scheduled tile sweep or phased equivalent with documented ordering: producer regeneration, existing population feeding, conserved predation, deprivation/mortality, resource-constrained recruitment, compatible-neighbor movement, actual human harvest/encounter transactions. Stable tie-breaks, no arbitrary reseeding. Avoid sequential overconsumption and double movement by using explicit available stocks and transfer budgets. Prey loss recorded exactly once; predator energy yield distinct from prey headcount. Encounter checks use actual hungry predator population and local accessible Pixels, not automatic attacks. Track group migration and births/deaths at boundaries; allow local recolonization from extant populations only. Global extinction remains meaningful; freshwater fish extinction irreversible under existing owner rule. No hidden guarantees of sustainability. Preserve existing founder invariants.

## Resource budget and evidence
Do not instantiate animal objects, individual genomes, per-animal pathfinding, or full ecosystem updates every Pixel tick. Derive static coefficients from compact catalog; use integer arithmetic and existing regional weather cache. An illustrative additional 8-byte record on every 6000 tiles costs 48000 bytes before padding/other memory; 16 bytes costs 96000. Not an approved RAM allocation. Prefer reuse/compact habitat-specific storage, bounded scratch, render-only sprites and 64-bit aggregate counters at appropriate scope. Benchmark actual struct sizes, heap/PSRAM, stack, CPU/tick, checkpoint bytes and SD wear on Elecrow. Record per-biome and per-waterbody populations, production, births, cause-specific deaths, catches, predation, transfers, occupied/empty habitat and time-to-extinction intervals; avoid per-tick tile history. Report no data as unavailable, not zero. Validate population conservation: initial + births + arrivals = current + deaths + harvest + departures (captures separately). Validate stocks and transfers, no cross-salinity movement except explicit compatible group, no freshwater from marine stock, no observer effects. Paired seeds 43/46 plus >=32 broader seeds; assess extinction, recovery, seasonal variation and device performance without forcing outcomes.

## Ordered implementation
1. Qualify current species breeding and ecology ledger, measure extinction mechanisms.
2. Add shared compact feeding/deprivation and habitat suitability candidates using current terrestrial counts and freshwater state. Reconcile conserved local transfers and recruitment.
3. Distinguish existing river/lake habitat statistics; test migration and local recovery. Add coarse aquatic food-chain groups after storage/CPU budget.
4. Propose versioned coastline/ocean generation and access rules for new disposable worlds; preserve official geography. Implement saltwater food chain only after this gate.
5. Connect predator encounters, hunting, fisheries, livestock, sanitation and later industrial pollution to common health/work/resource rules. Certify persistence, same-seed replay and device performance before admission.

References for qualitative distinctions, not numerical rates:
- NOAA aquatic food webs: https://www.noaa.gov/education/resource-collections/marine-life/aquatic-food-webs
- NOAA estuaries: https://www.noaa.gov/education/resource-collections/marine-life/life-in-estuary
- NOAA river habitat: https://www.fisheries.noaa.gov/national/habitat-conservation/river-habitat
- USGS river fragmentation: https://pubs.usgs.gov/publication/sir20235132/full


## First executable habitat candidate
Profile habitat-ecology is wildlife-breeding plus PG_HABITAT_ECOLOGY_PROBE. TerrainHabitat borrows the existing land map and uses a small species/biome eligibility table. Creation-only filtering occurs before admission inspection; accepted seed and initial species counts can differ from the legacy profile. No migration of a saved world, new serialized field, extra random stream or per-animal object. Existing resource score supplies local movement support; eligible neighboring tiles receive actual counts. Healthy groups of at least four may donate a pair while retaining two; isolated individuals may join another existing group. Resource-stressed groups transfer excess where supported; unsuitable origins attempt evacuation before residual displacement mortality. Stable checkerboard phases prevent ordinary same-pulse multi-tile movement. No creation from a zero global population, no guaranteed local recovery, no invented wildlife.

Freshwater uses existing hydrology links: compatible singleton groups can join, and viable groups can recolonize empty connected water on both checkerboard phases. No fish travel through disconnected land, no global reseeding. Existing forage, water support, birth/death/catch and conservation rules unchanged. Tests cover habitat restrictions, transfer conservation, breeding-size retention, global extinction, singleton reunion and disconnected freshwater. CI and comparative calibration pending. This candidate does NOT implement true marine geography, ocean trophic groups, animal attack mechanics, per-species nutrition or deprivation tolerance. Memory/performance still unmeasured; no device upload or official-world activation.
