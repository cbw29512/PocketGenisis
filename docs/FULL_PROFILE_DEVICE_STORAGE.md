# Full profile FAT checkpoint transaction (disposable candidate)

The existing PGID firmware is deliberately not the full-profile engine and
continues to refuse official worlds. This candidate is separate: the full
PGLF external-history codec can be used through a storage adapter without
pulling in the host-only scratch index implementation. A caller must supply
the real, validated index for the committed prefix. No flag or startup path
enables the official device.

The candidate stores a separately created PGIM identity in an empty,
dedicated directory. Each PGFD slot contains the existing PGLF bytes
followed by a versioned identity/generation footer and outer CRC. Each
transaction requires the same independent identity, validates the current
profile and archive commitments, alternates the inactive file, flushes it,
and checks the persisted bytes using a bounded readback buffer. Repeated
identical saves do not rewrite the card. The loader scans slots sequentially
rather than holding two complete serialized worlds. The legacy PGID
adapter reuses the same FAT file primitives without changing its wire
format or paths.

A torn slot allows a visibly degraded prior-slot recovery. An intact
foreign identity, unsupported format, conflicting generations, missing
selected history, or an invalid prefix fails closed. No automatic Genesis
or recovery from an intact but unqualified history is allowed.

Local qualification uses the actual unified codec and engine: create,
persist, restore, step, persist again, and reopen. It also tests explicit
creation, orphan refusal, exact-repeat behavior, foreign identity/seed/
cadence, rollback refusal, migration refusal and torn slot recovery.
Fixture uses the existing host disk index to verify the real prefix, so it
does **not** establish an ESP32-compatible archive index, on-device event
journal, RAM/headroom, power-loss durability or device acceptance. The FAT-backed immutable segment and scratch-index continuation below
addresses the remaining archive transaction, but complete runtime event
publication, target capacity and official adapter qualification remain
open. D10 and the release gate remain open.

## FAT archive continuation candidate

Reuse the host's exact PGLH segment, fixed-width death row and prefix
record codecs, fingerprint, genealogy, cause totals and carried-supply
checks through the shared index core. The FAT backend uses exclusively
created named, explicitly zero-filled scratch files and bounded
seek/read/write operations instead of POSIX sparse files or hard links.
Scratch is rebuilt from immutable segments on every open and never becomes
authoritative. Failed scratch mutation requires reopening/replay.

Segment publication is exclusive, flush-checked and byte-verified;
existing identical segments are idempotent, not overwritten. A scratch
append requires the exact published segment. An interrupted retirement
can resume only from the single next segment matching the concrete
resident death prefix. The device archive owner now uses the same
retirement transaction as the host: persist the new checkpoint before
replacing the live simulation. The large retirement state copy is heap
allocated rather than using the device stack. No existing firmware
startup path or official world identity is enabled.

The local fixture uses real unified Genesis identities, a controlled
extinction and the actual retirement owner; it reopens the 20 retired
identities from disk, advances, detects corrupt committed history, and
refuses missing space or unpublished segments. This exercises POSIX VFS
on a host with FAT-compatible operations, not a mounted physical SD card.
Runtime event journal, official adapter activation gates, and device
capacity/power-loss qualification remain open.
