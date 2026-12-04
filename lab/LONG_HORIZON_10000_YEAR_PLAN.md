# 10,000-year full-engine qualification

## Objective

Run the authoritative integrated full-engine profile for 10,000 simulated years before any Elecrow production flash. This is a laboratory-only experiment. It must preserve the exact world state, population genealogy, Garden state, research state, event state and annual evidence across interruption and resume.

A CLI horizon limit is not proof that a world can reach that horizon. The current full-engine profile is compiled with 4,096 mortal descendant slots and 8,192 resident-history slots. Its current PGLF checkpoint serializes the resident death archive, and its current runner stops when resident admission headroom is exhausted. The existing generic integrated external-history prototype is not a drop-in replacement: the full laboratory profile has a larger Citizen layout and additional economy, ecology, infrastructure, research and Garden components.

## Authoritative data schema

### External death-history segment

Create an immutable, create-only segment format for the exact full-lab Citizen layout:

- Magic, format version, full-lab profile identity, world seed and zero-based history-prefix ordinal.
- A bounded batch of at most 64 complete death records.
- Each record contains the complete canonical lab Citizen fields, death tick and death cause.
- CRC-32 over the complete segment payload.
- Records are chronologically ordered by death tick and then Pixel ID; IDs are unique; death provenance and Citizen fields pass the existing validators.

Segment files are append-only evidence. A published segment is never overwritten or deleted.

### Resident and external identity accounting

The World keeps its bounded resident archive tail. Older deaths move to immutable external segments. The identity equation becomes:

`next_citizen_id - 3 = external_history_count + resident_archive_count + living_descendant_count`

The two immortal founders are excluded from mortal identity accounting. External records do not consume resident RAM capacity. Resident active and history limits remain explicit and continue to produce a capacity stop if genuinely exhausted.

### Checkpoint envelope

The external-history full-engine checkpoint must bind:

- Requested and accepted seed, tick, cadence, map dimensions and capacity profile.
- Full-engine profile/rules identity and component schema versions.
- External history prefix count and fingerprint.
- Next Pixel ID and resident descendant/archive counts.
- Cumulative death totals by cause.
- Existing world, economy, ecology, infrastructure, research, annual-event and Garden components.

A checkpoint cannot be admitted unless the external prefix is complete, immutable, belongs to the same world/profile, and matches its fingerprint. The checkpoint's outer CRC and each component CRC remain mandatory.

### External portable-supply conservation

Death snapshots retain inaccessible carried food and water. Moving a death
record to disk must not change the lifetime supply ledger or make those
supplies available again.

- Derive cumulative external dead food and water from the immutable death
  records, using checked 64-bit addition. Rebuild on load and update only
  when a new verified segment is appended.
- The host simulation may cache these derived totals, but they must match
  the verified archive prefix at every checkpoint boundary. The existing
  prefix fingerprint binds the original Citizen supply fields.
- Validate gathered food = consumed food + spoiled food + living carried
  food + resident dead food + external dead food. Validate gathered water
  = consumed water + living carried water + resident dead water + external
  dead water. Use subtraction-based checks to reject overflow.
- Retirement transfers holdings from the resident dead bucket to the
  external dead bucket without altering gathered, consumed, shared or
  spoiled counters. No RNG, physical stock debit, or salvage is performed.
- Qualification must cover nonzero food/water in a retired adult death
  record, an interrupted retirement, repeated load, mismatch rejection,
  and unchanged conservation before/after retirement. A zero-supply
  fixture alone cannot qualify this invariant.
- Keep the additional accounting confined to the disposable full-lab
  archive profile; do not change Elecrow save semantics.

### Annual statistics

- Births: `next_citizen_id - 3`.
- Deaths: external history count plus resident archive count.
- Living mortals: resident descendants.
- Living population including founders: descendants plus two.
- Death causes: persisted external-prefix totals plus resident-tail causes.
- Per-Pixel birth/death events are written to the annual evidence segment before any corresponding resident death record is retired.
- No statistics writer may consume simulation RNG or change world state.

## State transitions

1. **Create:** explicitly create a fresh isolated experiment, bind seed and cadence, publish the tick-zero checkpoint and immutable run provenance.
2. **Load:** read checkpoint identity, load and verify the committed external history prefix, rebuild a bounded disk index, verify its fingerprint and genealogy, then decode all full-engine components into scratch state.
3. **Advance:** build a bounded replay-lineage cache from the verified history index and current resident records. Use the external-history-aware Simulation step path; do not call the legacy validator.
4. **Year boundary:** validate the resident tail against the immutable prefix, emit and flush annual statistics and individual evidence, then prepare any retirement.
5. **Retire:** publish and read back the next immutable history segment; append it to the disk index; prepare a candidate World with the retired records removed; synchronize Garden/research archive-change cursors; validate the candidate; publish the replacement checkpoint. Only after checkpoint publication may the candidate replace the current resident state.
6. **Interrupted retirement:** if the segment exists but the checkpoint still references the prior prefix, compare the segment byte-for-byte with the resident tail and finish that exact retirement before advancing another tick. Never regenerate or skip a year.
7. **Resume:** reproduce the same checkpoint bytes, yearly statistics, event history, Pixel identities, building history and final digest as an uninterrupted run.

Full-prefix validation is required on initial load. During a running segment, use the bounded replay-lineage cache and validate newly appended records incrementally; do not rescan the entire lifetime archive every simulation tick or every year.

## D1000 event qualification

The annual world-event catalog is a separate pre-run gate. The current catalog has 62 weighted definitions; its first 604 faces are ordinary, and its final exceptional event occupies one face. This does not implement the requested 1–10 catastrophic band, 990–1000 exceptional-positive band, or 1,000 distinct named outcomes.

The corrected catalog must have exactly 1,000 unique face identities and names, deterministic roll-to-face mapping, explicit category/effect metadata, and no unimplemented effect presented as active. Rolls 1–10 must resolve to the approved catastrophic band; rolls 990–1000 to the approved exceptional-positive band. Exceptional-positive outcomes may improve Pixel/world statistics but must not create people or resources from nothing. Temporary effects must preserve their approved duration and expiry semantics. The catalog export and annual event log must identify the exact face, name, category, enabled mechanics and applied effects.

## Qualification sequence

1. Unit-test full-lab death-segment encoding, CRC, profile binding, chronology, duplicate IDs, disk lookup and append.
2. Integrate external history with the full PGLF component checkpoint, Garden/research state, annual evidence and crash recovery.
3. Prove uninterrupted versus resumed equality at 2, 10, 100 and 1,000 years, including an interruption after segment publication but before checkpoint publication.
4. Correct and qualify all 1,000 D1000 outcomes and the agreed tail bands.
5. Benchmark normal cadence (43,200 ticks/year), checkpoint cost, CPU, peak RSS and disk growth on the NucBox.
6. Run seed 47 to 10,000 years, preserving every annual summary and immutable segment. Then run matched additional seeds and audit demographic, survival, resource, research, event and settlement statistics.
7. Do not flash the Elecrow until the full long-run and device-specific qualification gates pass.

## Explicit non-goals

- No changes to Elecrow saves or production firmware in this work package.
- No increase to the biological population cap merely to hide an admission failure.
- No dropping or sampling away lifetime identity/death history.
- No artificial births, resource grants, event effects or scripted technology progression to make the run survive.
- No GPU inference dependency; this is a deterministic CPU simulation.
