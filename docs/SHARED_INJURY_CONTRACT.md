# Shared injury foundation and recordkeeping gate

Owner direction: accurate recordkeeping is the primary release gate. Nature's hazards and Pixel-driven disruptions must share health and mortality primitives. This change introduces deterministic saturating injury arithmetic and a transient source receipt; it does not activate new hazards.

State: existing Citizen.health remains the sole current health value. Injury source, before/after health, actual damage and outcome are transient receipt fields, not a new persistent Citizen component. Sources are proposed classifications, not serialized DeathCause values. Caller owns actual exposure admission and sanctuary checks. Already-dead targets cannot be damaged again; protected targets remain unchanged; immortal targets have a health floor of one. No added RNG, health recovery, resource grants or population correction.

Existing disease, deprivation and predator proposal arithmetic reuses the same resolver without changing its probability, admission, recovery or existing mortality paths. Unit fixture compares old arithmetic across every live health value and 0–200 damage, all sources and both mortality policies. Full profile replay and CI still required.

## Mandatory evidence before activation

- Current mortality treats an already zero-health citizen as disease. Do not feed new lethal injury into that path. Introduce explicit versioned lethal attribution at the authoritative boundary, reconcile pregnancy/guardian consequences, archive reservation and death ordering.
- Preserve existing six DeathCause numeric IDs. Audit RAM validators, disk codecs, history index and prefix counts, checkpoint identity, aggregates, CSV/JSON, observer and report readers before adding causes. Old readers must reject incompatible records or perform an explicitly qualified migration; never mislabel or silently drop causes.
- Each admitted encounter records stable world/event/Pixel identity, exact tick and local context, actual exposure and species where applicable, rule identity, actual probability inputs and draws, outcome, health and resource deltas. An injury receipt records actual applied damage, not hypothetical damage. Fatal injury references exactly one death record. Record a primary cause separately from genuinely observed contributing factors; no fabricated attribution.
- No fabricated event IDs, retroactive reconstruction of missing details, duplicate fatalities, or treating observer inference as authoritative fact. Distinguish zero, unknown, unrecorded and censored. Keep failed, escaped and neutral outcomes as appropriate for opportunity denominators.
- Keep a bounded active state and bounded evidence buffers; append durable history outside the authoritative noexcept tick. Evidence overflow or failed persistence must fail closed, not silently truncate. Checkpoint and committed evidence must agree; recover interrupted publication without double-applying events. Observer queries never change world state or RNG.
- Qualification: deterministic replay, archive roundtrip, exact source/cause reconciliation, duplicate prevention, pregnancy/genealogy conservation, founder and Eden protection, storage interruption, malformed records and target hardware budget. No new hazard activation before evidence qualification.

No numeric hazard calibration, new persistent injury or official firmware behavior is approved by this foundation alone.
