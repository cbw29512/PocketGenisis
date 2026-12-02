# Proposed contract: retired death import

**Needs ChatGPT review before implementation.**

This document is a contract proposal only. It does not import PGHS, does not write a reader, and does not change `core/`, `storage/history_segment.hpp`, or `storage/host_history.hpp`. `external_retired_death_import` stays `unavailable` until this contract is accepted and a later change implements it, integrates it, and verifies it.

The bytes to import are the PGHS death batches audited in `docs/PGHS_DEATH_ARCHIVE_AUDIT.md`.

## Authority

Import is read-only. The source file stays in place. The observatory copies an accepted record into its own sealed log as a `pixel_death` that cites `world.archive` only when the record came from an authoritative engine death archive. It does not invent a birth, a name, a technology event, or a cause the segment does not contain. Display names stay a presentation mapping computed under the existing naming rules; they are not stored as if the engine had emitted them.

A PGHS record that fails version, checksum, or `valid_segment` checks is not imported and is not repaired.

## Version and checksum

Accept only a segment whose magic is `0x53484750`, whose `history_version` is the version this importer was built to read, and whose rules uint16 equals the `checkpoint_rules` paired with that version. The default build today is history version 1 and checkpoint rules 17, with drive fields omitted. Version 2 exists only when both fatigue and reproductive-drive probes are compiled; this proposal does not accept version 2 until ChatGPT says that layout is authoritative.

The trailer must be the CRC32 of the preceding bytes, as `storage/byte_codec.hpp` computes it. A mismatch rejects the segment. CRC32 is an integrity check against accidental damage. It does not prove which device wrote the file.

## Identity

ChatGPT requirement: authoritative state must carry a permanent world UUID before an imported death may be attached to a world. PGHS does not contain one. The importer must not derive a UUID from the seed, the directory name, or a random source. The caller's observatory `world_id` may be used only when it is the same UUID the engine stored. Until that engine field exists, import refuses to bind and reports incomplete world identity.

Pixel id is the citizen `id` inside the death record. Import keeps that id. It does not renumber, and it does not allocate ids for people who are absent.

The death ordinal is the PGHS `first` ordinal plus the record's position in that batch. It is not a citizen id. The committed prefix is the watermark that says how many ordinals are authoritative. PGAW (`storage/archive_checkpoint.hpp`) already stores that count beside a resident world, still without a UUID. ChatGPT needs to say whether that PGAW prefix, once it is bound to the world UUID, is the watermark import may trust, or to name the successor field. The authoritative source watermark is the committed death count in a UUID-bound, validated PGAW checkpoint or its versioned successor. The observatory maintains a separate durable imported-prefix cursor, never exceeding the source watermark. Import never modifies the source watermark.

## Idempotence

Importing the same bytes for the same (world UUID, first ordinal) twice adds the deaths once. A later attempt with different bytes for that ordinal is a conflict: write nothing, keep the previous sealed copy, and report the ordinal. A citizen id that already has a different death payload in the observatory or earlier in the prefix is a conflict of the same kind. Re-delivery of the identical attested death is a no-op.

## Interrupted import

Progress is the observatory imported-prefix cursor, bounded by the authoritative source watermark, not "whichever `.pghs` files happen to be in the directory".

- An ordinal at or beyond the source watermark is not committed history, even if a file is present.
- A crash after a segment is durably linked and before the watermark advances leaves that segment uncommitted. The next attempt reads it. If the bytes still match the source and pass validation, the attempt may commit that one segment and advance only the observatory imported-prefix cursor by its count. If the bytes differ, the attempt stops on the conflict and does not delete the file.
- A crash during validation advances nothing.
- The retry does not skip a hole. The next ordinal must be exactly the imported-prefix cursor.

## Incomplete history

The import report says the history is incomplete when:

- The world UUID is missing from authoritative state.
- The source prefix is not contiguous from ordinal 0, or the imported cursor exceeds it.
- A segment inside the prefix is missing, fails CRC, or fails version or rules checks.
- Issued mortal identities are not covered by the imported prefix, the resident death tail, and the living descendants. Coverage is the check `valid_history_view` already performs for a host index. Import does not synthesize the missing deaths to make the range look dense.
- The observatory was attached after founding, so births and earlier life were not observed. Those gaps stay gaps.

The report names the first missing or rejected ordinal and the reason. It does not publish a zero in place of the missing records, and it does not mark `all_time` true.

## Engine architecture review requirements

A UUID in a checkpoint alone does not authenticate legacy PGHS segments. Require an authoritative, durable binding of the world UUID to the committed segment identities and contents, via a versioned archive format or committed manifest. Legacy seed-only segments without proven provenance remain unbound; do not silently migrate them. Validate this association before importing or aggregating. CRC is corruption detection, not authentication.

These requirements are accepted for design; implementation and production certification remain pending.

## Out of scope

No change to simulation mechanics, Garden delivery, personalities, or files under `core/`. No change to the PGHS encoder. No contact with a live device. Accepting this document does not certify the archive.
