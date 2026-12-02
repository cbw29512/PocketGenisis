# Proposed contract: all-time aggregation

**Needs ChatGPT review before implementation.**

This document is a contract proposal only. It does not add an aggregator, does not set `all_time` to true, and does not change `core/` or the simulation. The host observatory log remains one experimental binding. `disk_backed_all_time_aggregation` stays `unavailable` until this contract is accepted and a later change implements it, integrates it, and verifies it.

## Purpose

An all-time aggregate is a derived view over sealed observatory history for one permanent world. It may count and list only facts those sealed inputs already contain. It is not a new event source.

## Requirements for ChatGPT

The engine does not provide a permanent world identity today.

- `core/world.hpp` `World` has `seed`, `tick`, and `next_citizen_id`. It has no UUID field. A search of that header finds none.
- `docs/DATA_SCHEMA.md` already records that a seed is not a unique world identifier, and that a UUID is mandatory before an official founding.
- PGHS and PGAW store the seed and, for PGAW, a generation and a committed death-ordinal count. Neither file stores a world UUID.

ChatGPT needs to add a permanent world UUID to authoritative state before any aggregate may be called all-time. The UUID must be stable across checkpoint, retirement, and restart. The observatory must not mint one, and must not treat a caller-supplied `world_id` as that UUID until the engine state actually carries the same value. Until that field exists, every aggregate reports incomplete world identity and `all_time` stays false.

Pixel identity stays the engine citizen id: a uint64 assigned by the simulation, mortal ids starting at 3, monotonic, never reused inside that world. The aggregate key is the pair (world UUID, citizen id). This contract does not define a second id.

## Inputs

- Sealed `pocketgenesis.history.segment.v1` files whose manifest CRC matches, for one binding.
- After the retired-death import contract is accepted and implemented, that import's committed prefix for the same world UUID. Until then, deaths that exist only in PGHS are absent, and the aggregate says so.

The aggregate does not read probe-only lab sinks, catalog tables, or live device memory.

## Idempotence

Recomputing from the same sealed inputs produces the same document. A death, birth, technology event, or catastrophe is included once. The inclusion key for an observatory event is its stable event ordinal within its world binding. Segment ordinals identify batches, not individual events. Deaths additionally reconcile across sources by (world UUID, citizen id): equivalent attested death facts count once; conflicting facts block publication. The inclusion key for an imported death is (world UUID, death ordinal) and it must name the same citizen id on every recomputation. A second copy of the same ordinal is not a second event. Two different payloads for one ordinal are a conflict: the aggregate is not published, and no count is invented to paper over it.

## Interrupted work

The aggregate is disposable derived data. A crash while writing it discards the partial output and the next run starts from the sealed inputs again. The run must not append into a sealed observatory segment or a PGHS file to "finish" the aggregate.

## Incomplete history

The document reports incomplete history, in words, when any of these are true:

- The world UUID requirement above is unmet.
- Observatory coverage is anything other than a continuous observation from founding, including `attached_after_founding`, `observation_interval`, and `birth_not_observed`.
- A committed retired-death prefix is required by the binding and is missing, short, or checksum-invalid.
- An ordinal or citizen id has conflicting authoritative facts across inputs; identical re-delivery is not a coverage gap.

An incomplete aggregate still shows the events that were attested. It does not fill a gap with a zero count, a synthetic death, a synthetic birth, or an apocalypse. `all_time` is false whenever the report is incomplete. A complete report is still not production certification.

## Engine architecture review requirements

A UUID in a checkpoint alone does not authenticate legacy PGHS segments. Require an authoritative, durable binding of the world UUID to the committed segment identities and contents, via a versioned archive format or committed manifest. Legacy seed-only segments without proven provenance remain unbound; do not silently migrate them. Validate this association before importing or aggregating. CRC is corruption detection, not authentication.

These requirements are accepted for design; implementation and production certification remain pending.

## Out of scope

No change to Garden, Watcher, personalities, technology rules, ecology, PGHS, PGAW, PGCP, or any file under `core/`. No merge and no device I/O.
