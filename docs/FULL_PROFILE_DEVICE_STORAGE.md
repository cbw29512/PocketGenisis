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
journal, RAM/headroom, power-loss durability or device acceptance. The
remaining device runtime work includes FAT-backed immutable segment and
scratch index integration and complete runtime event publication. D10 and
the release gate remain open.
