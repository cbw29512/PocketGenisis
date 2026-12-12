# Unified runtime evidence on a bounded-handle storage candidate

The opt-in FAT evidence stream uses the existing full-engine source writers
and unchanged receipt CSV encodings. Each stream buffers 512 bytes and
opens one file only for a bounded append or explicit flush. Creation is
exclusive, changed file extents fail closed, and failed partial appends
are never retried. The host default remains ordinary ofstream. The derived
name registry uses the existing FAT scratch allocator instead of unlinking
an open file or relying on positioned POSIX writes.

A disposable **host qualification** wrapper invokes the existing unified
runner against the real FAT death index and alternating checkpoint
adapter. It publishes and validates the actual committed receipt segment
before advancing the checkpoint, including independent world identity,
the existing evidence file manifest, exact range continuity and complete
committed-prefix validation on restart. A failed receipt write must not
advance the checkpoint. The wrapper uses the existing host metadata and
directory publication implementation; this is not yet a physical FAT
power-loss guarantee or a firmware startup path. The wrapper resolves pending death retirement through the existing archive
owner before advancing and retires resident deaths only after evidence and
the resident checkpoint are committed.

The controlled fixture executes two three-tick segments with a 12-handle
process limit, reconstructs the derived lookup on reopen, verifies the
actual initial founder-created cohort, and rejects altered committed
receipts and attempted duplicate source files. No probabilities or
simulation mechanics change. This does not certify complete semantic
coverage of every lifetime owner, cryptographic protection against a
rewritten manifest, bounded total target RAM, device-native metadata
publication, or release readiness. D10 and D11 remain open.
