# Building identity and lifecycle evidence contract

Status: first disposable lab/observatory implementation. This is not a canonical production building save format and does not authorize changing the Elecrow world.

## Objective

Give every actually constructed site a stable identity across all lab evidence segments, expose its current observed state, and preserve attributable construction and maintenance events. The public observer must be able to distinguish a building's current state from its history. Never infer a building from population, settlement labels, tile stocks or artwork.

## Data schema

The evidence CSV is versioned by its header and the enclosing immutable lab run/segment manifest.

### Building identity

- `world_id`: immutable UUID supplied by the observatory publication manifest; all building and event IDs are scoped to it.
- `building_local_id`: unsigned decimal string equal to the immutable `Site.started` simulation tick.
- Public `building_id`: `<world_id>:building:<building_local_id>`.
- `site_slot`: current profile-local slot, diagnostic only; never part of public identity.
- `building_kind`: exact blueprint catalog name.
- `tile`, `x`, `y`: actual construction location. For the current 100×60 map, `x = tile % 100` and `y = tile // 100`; event and final-sample coordinates must agree with the tile and remain in bounds.
- `started_tick`: original start tick; unchanged by resume.
- Current engine invariant supporting the provisional identity: only one construction project may start per tick, a site slot is not reset after completion/abandonment, and a project retains its original start tick through resumption. The evidence adapter rejects duplicate non-empty start ticks. If concurrent starts or site reuse are introduced, this identity derivation must be replaced by a canonical persisted entity allocator before that mechanic is admitted.

### Building event row

`tick,event_kind,building_local_id,building_kind,site_slot,tile,x,y,started_tick,finished_tick,builder_id,work,required_work,stage,condition_percent,repairer_id`

Allowed event kinds are `started`, `resumed`, `completed`, `abandoned`, and `repaired`. Event ID is derived by the consumer as `<world_id>:building:<building_local_id>:<tick>:<event_kind>`. The site start event is the identity origin. A repair event is emitted only from a real shelter-condition repair timestamp and its recorded worker. No event is generated for an unsupported upgrade, demolition, road, bridge or structure type.

### Current building sample row

`tick,building_local_id,building_kind,site_slot,tile,x,y,started_tick,finished_tick,last_work_tick,builder_id,stage,work,required_work,condition_percent,last_repair_tick,last_repairer_id,manager_id,manager_since,manager_last_near,manager_assignments,manager_vacancies,occupied_beds,bed_capacity`

A blank field means the compiled profile does not track that property; it is not zero. Condition, repair, responsibility and occupancy are populated only where their actual profile state exists. The sample is a point-in-time view, not a replacement for the append-only event history. The validated public summary derives total non-empty construction sites and counts by actual stage and blueprint kind from these final samples. A separate `world.building-counts.csv` row (`tick,site_count`) is emitted at every sample boundary, including a zero-building world; the site_count includes every non-empty site (active, complete or abandoned) and must equal the number of sample rows at that tick.

## State logic

1. After each successful integrated tick, inspect the returned construction event and the actual non-empty site that matches its kind and tile. Require exactly one match and a nonzero original start tick.
2. `started` creates a new local identity. `resumed` must refer to an existing abandoned identity. `completed` and `abandoned` must refer to an existing building project. A project keeps the same identity across all these transitions.
3. For each completed shelter, compare the actual `last_repair` timestamp with the previous observation. A strictly newer timestamp at the action tick emits one `repaired` event with the actual repairer ID. Maintenance runs before the clock advances, so after a completed step the action tick is `world.tick - 1`. No repair event is inferred from condition changing for any other reason.
4. At each segment boundary, write a current sample for every non-empty site, including its actual stage and work. Blank unsupported fields remain blank.
5. Evidence is flushed with the segment and included in its exact file inventory/checksum manifest. A failed/incomplete segment is orphaned by the runner and is never included in the committed history. The same seed and tick replay must produce byte-identical building events and samples at matching boundaries.
6. A consumer merges committed segments by numeric start tick, end tick and attempt (never lexicographic filename order), then validates every sample boundary against only the lifecycle events available by that tick. Check permanent identity, location, stage, work bounds, active builder, repair tick/worker, responsibility and occupancy at each boundary; reconcile the final sample with the final event state. Across successive samples for one building, completed work and last-work tick are monotonic; an increase in work must advance the last-work tick. A completion actor must match the active builder established by the latest start/resume event; an actor-less abandonment is allowed only when the engine cannot resolve a living builder. The active builder and assigned manager must be alive at each sample boundary. Gaps, duplicate events, unknown kinds, impossible transitions, mismatched site data or missing samples fail closed.

## Current limits and explicit non-claims

- The six existing construction archetypes are the only renderable catalog types. Site capacity is still bounded by the current compile-time profile.
- Shelter condition, maintenance, manager responsibility and occupancy are implemented only for the supported hut/shelter path.
- No canonical persisted building ID or general event journal exists in the simulation checkpoint yet. This increment derives a deterministic lab identity from the immutable start tick and binds it to the world UUID at export.
- No implemented upgrades, demolition/destruction, replacement, multi-tile footprints, roads, bridges, railways, monuments or general settlement entity IDs. These remain unavailable, not empty or simulated.
- A completed site remains a completed site; an abandoned project is not a destroyed building. Do not report abandonment as destruction.
- Lab evidence and public experimental snapshots are not official Elecrow-world history.

## Acceptance

- Host tests cover identity uniqueness, start-tick immutability across resume/completion/abandonment, event transition validity, real repair attribution, unsupported fields, malformed/duplicate records and final-sample reconciliation.
- The full-engine resume test compares building event history and final building samples between split-process and uninterrupted runs.
- Segment manifests include both files and reject missing, changed or ahead-of-checkpoint evidence.
- Public snapshot tests validate world-scoped IDs, event IDs, chronological transitions, final state, actual worker attribution and null/unavailable fields.
- No simulation rules, RNG streams, checkpoints, official saves or Elecrow firmware are changed by this lab evidence increment.


## Provenance validation
Every historical builder or repairer reference must resolve to a Pixel in the same immutable world's living/deceased directory. A current active builder or assigned manager must resolve to a living Pixel at the snapshot tick; a historical repairer or contributor may since have died. The public adapter must reject dangling actors, actors recorded before birth or after death, duplicate local IDs, duplicate event IDs, globally out-of-order events, unknown catalog kinds, malformed CSV field counts, incomplete segment prefixes and final sample/event disagreement. A blank actor means the engine recorded no actor for that transition; it must never be replaced with a guessed Pixel.
