# PGHS death archive audit

This is an audit of the death-segment format that already exists in `storage/history_segment.hpp` and `storage/host_history.hpp`. It does not change that format, and it does not certify it for a device or for the observatory. Nothing here is production-certified.

The observatory log (`pocketgenesis.history.segment.v1`, magic PGOB) is a separate directory. This audit does not treat PGOB as PGHS.

## Layout

A segment is one immutable batch of death records, not a world checkpoint and not a journal of births, technology, construction, or catastrophes.

On-disk name, from `publish_segment`: `history-<first>.pghs`, where `<first>` is the decimal form of the segment's first death ordinal.

Encoding is little-endian, through the same `Writer` / `Reader` as PGCP:

| Order | Field | Type | Notes |
|---|---|---|---|
| 1 | magic | uint32 | `0x53484750` (`PGHS`) |
| 2 | history_version | uint16 | See versioning |
| 3 | checkpoint_rules | uint16 | Must equal the compiling `checkpoint_rules` |
| 4 | seed | uint64 | Copied from `World.seed` |
| 5 | first | uint64 | Zero-based death-ordinal of the first record in this batch |
| 6 | count | uint16 | 1 through 64 (`segment_capacity`) |
| 7 | records | repeated | `citizen_fields` snapshot, then `death_tick` uint64, then `cause` uint8 |
| 8 | crc | uint32 | CRC32 of every byte before this field |

`extract_segment` copies `archive[first, first+count)` from a `World` that already passes `valid_population`. The ordinal is an index into death chronology. It is not a citizen id.

Default `citizen_fields` (`history_drives == false`) writes, in order: `id`, `x`, `y`, six personality bytes, `hunger`, `thirst`, `action`, `parent1`, `parent2`, `birth_tick`, `guardian_id`, `guardian_since_tick`, `purpose`, `health`, `lifespan_years`, `birth_outcome`, then each disease slot's `illness`, `immunity`, and `resistance`. Probe-only citizen fields are absent unless that probe is compiled in. `history_segment.hpp` refuses to compile if maintenance, portable-supply, or resource-memory probes are on, and it refuses a fatigue probe without the reproductive-drive probe or the reverse.

## Versioning

`history_version` is 1 on the default build. It becomes 2 only when both `PG_FATIGUE_PROBE` and `PG_REPRODUCTIVE_DRIVE_PROBE` are defined. A reader rejects a version other than the one it was compiled with, and it rejects a `checkpoint_rules` value other than the compiling `checkpoint_rules` (17 in `storage/checkpoint_format.hpp` at the time of this audit).

There is no independent history-rules field. A rules bump in the checkpoint header makes older PGHS bytes fail decode even when the death records themselves did not change shape. Version 2 is a different citizen layout, not a superset a version-1 reader can skip.

`decode_segment` also rejects a payload shorter than 30 bytes or larger than `checkpoint_limit` (128 KiB).

## Checksum

The trailer is the CRC32 already used for PGCP (`storage/byte_codec.hpp`): init `0xFFFFFFFF`, polynomial `0xEDB88320`, reflected, final bitwise invert, over the bytes before the trailer. A mismatch throws `history CRC mismatch` and returns no records.

`publish_segment` writes a temporary file, fsyncs it, reads it back, and publishes with `link`, which cannot replace an existing name. The directory is fsynced after a successful link. An identical re-publish of the same bytes is a no-op. Different bytes at the same path throw `immutable history conflict` and leave the original file in place.

CRC32 can show that the bytes still match the trailer. It does not identify a device, a world, or an author. It is not a signature.

## What a valid segment proves

`valid_segment` accepts a batch only when all of the following hold:

- The batch is non-empty and has at most 64 records, and `first + count` does not overflow.
- Each citizen id is at least 3. Parents pass `valid_pair`, and `parent2 < id`.
- `birth_tick` is non-zero and not after `death_tick`. Lifespan is 60 through 80 years. `valid_agent` accepts the snapshot.
- `valid_death_outcome` accepts the pair: cause is one of starvation (1), dehydration (2), old age (3), childbirth (4), disease (5), parental childbirth (6). Old age requires health other than 0. Every other cause requires health 0. Disease requires an ill snapshot. Childbirth requires `BirthOutcome::fatal` and `death_tick == birth_tick`. Parental childbirth requires an adult or elder stage at `death_tick`.
- Inside the batch, `(death_tick, citizen id)` is strictly increasing, and no citizen id repeats.

`load_segment` additionally requires the file's seed and `first` to match the caller's seed and the ordinal in the filename.

`HistoryIndex::load` walks a caller-declared prefix. It loads `history-<ordinal>.pghs` at the next ordinal, refuses a segment that would cross the declared prefix, refuses a chronology break across the segment boundary, and refuses a citizen id already present. Ordinals past the declared prefix are ignored. That prefix count is a property of the caller (PGAW stores it beside the resident world), not a field inside the PGHS file.

Taken together, a decoded prefix can show: these death snapshots were byte-stable, internally ordered, unique by citizen id within the loaded prefix, and associated with a seed. When a PGAW checkpoint and `valid_history_view` also pass, the resident tail plus that prefix can show that issued mortal ids `3 .. next_citizen_id-1` are covered by the loaded deaths, the resident archive, and the living descendants, with genealogy checks against that view.

## What it cannot prove

- A world. `World` has no UUID. PGHS stores `seed` only. `docs/DATA_SCHEMA.md` already says a seed is not a unique world identifier. Two worlds can share a seed. A directory path is not an identity.
- That the batch is the complete death history. One file is at most 64 deaths. Completeness depends on a prefix the segment does not contain. A missing earlier file is a load failure only when something asks for that ordinal. An uncommitted later file is invisible to a shorter prefix.
- Births, technology, construction, catastrophes, apocalypse, personality changes, careers, skills, or attribute history. Personality, position, hunger, thirst, health, and diseases are one snapshot on the death record, not a log of how they changed.
- That the ordinal is a citizen id, or that citizen ids are dense inside one segment. Density of `3 .. next_citizen_id-1` is a property of the full history view, not of one PGHS file.
- Cross-world identity. Citizen id 3 in one seed is not the same Pixel as citizen id 3 in another.
- Authorship or device of origin. CRC32 and `link` publication do not sign the bytes.
- A row in the observatory. No observatory code reads PGHS. `external_retired_death_import` stays unavailable.

PGAW (`storage/archive_checkpoint.hpp`, magic `0x57414750`) is the host prototype that pairs a generation and a committed death-ordinal count with a resident world payload. It still carries no world UUID. This audit does not adopt PGAW as the observatory store.
