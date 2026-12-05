# Personality evidence and replay candidate

The owner requires accurate historical records as the primary feature. This change supplies a world-bound record format for admitted personality experiences and exact arithmetic replay. It does not assert that an experience actually occurred: that must be independently established by the authoritative event owner.

## Wire schema (PGPE v1, personality law v2)

Each fixed 95-byte little-endian record contains magic, codec version, personality law version, world UUID, compiled profile ID, accepted world seed, Pixel ID, source event ID, simulation tick, individual experience sequence, experience category, impact tier, significance, zero-based d100 face, six before and six after traits, selected trait (six is no selection), signed requested/applied changes encoded as delta+10, and IEEE CRC32. A no-change result has the same record format as a trait change. World UUID and profile are independently supplied by the reader. CRC protects against accidental corruption, not tampering.

## Dice and validation

The experience roll uses the existing bounded SplitMix64 generator in a separate domain keyed by accepted world seed, individual ID and source event ID. It does not consume the reproduction, survival or world-event RNG streams. Reusing a source event ID for the same individual returns the same roll; a new sequence alone cannot create a new dice opportunity. Actual source event uniqueness is an independent admission requirement.

The codec rejects malformed fields, foreign world/profile/seed/law, inconsistent deltas or wrong event-derived roll. Replay verifies all previous and resulting traits, next sequence, nondecreasing tick, correct die and exact resolver result before mutating the projected state. Natal traits remain unchanged. Record arithmetic validation alone is not historical proof. A full lifetime audit must independently verify each source, actual participation, deduplication and checkpoint-aligned prefix; reconstruct from the recorded birth personality and compare with authoritative live/death record.

## Remaining integration

No live event scheduler, persistent journal writer, world UUID binding to the full-lab run, event registry or checkpoint publication has been activated. Do not interpret candidate receipts as actual world events. The next gate is one real event-owner integration (e.g. verified parenthood or earned mastery), with unique source IDs, actual participants, rollback-safe evidence capacity and atomic publication. Catastrophe participation must be wired to actual hazard execution, not an annual selected face. Keep bounded working memory and external append-only evidence; no observer-generated rolls.

Tests cover 200 sequential candidate events, exact state reconstruction, no-change evidence, foreign context and malformed record rejection. Automated qualification remains pending. No benchmark restart or firmware deployment.
