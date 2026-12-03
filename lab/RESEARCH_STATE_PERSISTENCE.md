# Full mortal research-state persistence component

The PGRS v2 component stores the complete disposable mortal-research subsystem at a completed tick: community identities and annual technology/probability records, unique contributor totals for the current year, each holder's contribution-year marker, holder knowledge, first-discovery attribution, active experiment slots and work progress, material-debit totals, abandonment/loss/teaching counters, and research scheduling cursors.

The envelope uses explicit fixed-width fields, a CRC, and a profile identity bound to map dimensions, active/history capacities, technology count, work requirement, annual and active simulation cadence, the research rule fingerprint (technology prerequisites, material costs, base chances, complexity modifier, workforce curve, and contributor aggregation policy), world seed, tick, next citizen ID, living population count, and archive count. Decode occurs into a scratch snapshot and rejects malformed counts, booleans, annual records, stale holders, dead researchers, duplicate assignments, mismatched community/technology state, invalid accounting, foreign world context, and corrupted bytes before the snapshot can be installed.

The compatibility `job` mirror is reconstructed from the first active experiment. The per-tick `excluded_worker` lease is intentionally not persisted and must be clear at the checkpoint boundary. The world/biological component must be decoded and validated first; this component binds to that world but does not serialize it.

The test exercises two simultaneous experiments, a completed annual research record, exact round-trip, install, corruption and identity rejection, and 80 deterministic resumed research ticks against uninterrupted execution. This is a research-state building block, not yet the complete integrated-world checkpoint or save/recovery admission path.


A mortal becomes a contributor only after completing at least one paid research-work tick. Each mortal is counted once per simulation year in their community, even if they work on several technologies. The community's current-year contributor total is supplied to the existing diminishing-returns workforce curve when an experiment resolves. Same-tick completions see the same precomputed contributor total; residents and population size alone do not increase research probability.
