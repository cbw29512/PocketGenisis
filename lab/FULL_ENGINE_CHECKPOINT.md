# Full-engine checkpoint contract

The PGLF v1 composite checkpoint is the authoritative restart boundary for the headless full-engine laboratory profile. It is a composition of independently versioned, CRC-protected components:

1. World and biological population/history.
2. Economy: farming, soil, irrigation, livestock, manure, and founding admission record.
3. Ecology: terrain, minerals, drainage, wildlife cohorts/condition/forage, fish, and ecological ledgers.
4. Infrastructure: construction, storage, shelter, upkeep, housing, and residences.
5. Mortal research: community annual records, contributor totals, holders, first discoveries, and every active experiment.
6. Annual world-event state.

The outer PGLF envelope binds the component lengths to the world seed, tick, cadence, map/capacity profile, and a composite profile identity. The identity includes the component schema/rules versions, the full-engine persistable-rules identity, and the research/economy rule fingerprints. Each component has its own CRC; the outer envelope has a second CRC.

Decode is dependency ordered and scratch-only: restore the world first; validate economy; restore research; use the restored livestock counters to validate ecology; restore infrastructure against the restored world and research; then restore annual events. The assembled state must pass the integrated-world validator and persistable-rules compatibility check before a snapshot can be installed into a fresh Simulation. A failed decode or install leaves the destination simulation unchanged.

The full checkpoint test covers round-trip equality, CRC/truncation rejection, fresh-simulation restore, and 240 continued ticks compared against uninterrupted execution. The golden-horizon world digest now hashes the exact PGLF bytes, so its fingerprint covers every field that can be restored rather than a hand-selected subset.

**Remaining deployment work:** the codec and deterministic resume contract are implemented separately from the lab runner's command-line file I/O. The next integration step is an atomic checkpoint writer plus explicit resume/checkpoint options for the long-running NucBox lab process.

## Composite wire budget

Both resident and external-history envelopes now derive their conservative maximum from the existing component codec limits, with the exact length table, archive identity fields and CRC included. Individual lengths are checked before copying component buffers. The shared host read/publish cap accommodates the larger external envelope. No on-wire fields or simulation rules change. Boundary tests exercise all maxima and CRC-valid oversized length declarations; this does not establish measured peak RAM or long-run disk recovery. Those remain separate qualification requirements.
