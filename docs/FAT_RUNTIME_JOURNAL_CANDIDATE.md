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
advance the checkpoint. The wrapper originally used the host publication path; the FAT VFS
publication protocol below replaces it. This is not yet a physical FAT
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

## Checkpoint-bound journal (PGFD version 2)

The runtime journal now requires the explicit PGFD v2 slot format. The
legacy standalone archive uses v1 unchanged; neither reader accepts the
other version through fallback or implicit migration. A v2 footer commits
the number and rolling fingerprint of the ordered journal segments. The
fingerprint streams the full length-delimited file names and actual bytes
(including the segment manifest), rather than trusting the manifest CRCs
alone. The independent world identity remains checked per segment. The
fingerprint is an integrity check, not a cryptographic signature.

Before admitting an existing checkpoint or committing a new interval, the
runner verifies the prior committed prefix. A changed receipt with an
updated, otherwise valid manifest no longer passes. Prefix verification
occurs before quarantining future attempts. A new slot advances the
journal exactly one interval; same-tick death retirement must preserve
the entire commitment. An unbound save cannot advance a journal world.
Tests exercise the actual 3+3 tick full runtime, rewritten-manifest refusal,
legacy reader refusal, no mutation on rejected prefixes, and both slot
versions through the existing shared death retirement owner. This does
not qualify physical FAT metadata durability, capacity or deployment.

## FAT VFS publication without directory renames

The disposable runtime now uses exclusive `.attempt` directories rather
than the host runner's `.pending` to `.segment` rename protocol. Source
files are flushed before the immutable, exclusively created
`segment.meta` is flushed and read back. The following bound checkpoint
admits that attempt; the directory name alone does not establish a commit.
The directory encodes its start and planned end, and a committed manifest
must start there and finish within the planned range and checkpoint.

On restart, future attempts (including torn or missing metadata) are
quarantined with an exclusive, read-back-verified abandonment marker only
**after** the checkpoint-bound prefix validates. Existing attempt content
is never deleted, renamed, truncated or reused. A torn abandonment marker
fails closed for explicit recovery. The original host publication path
and reader remain unchanged; legacy disposable runtime directories need
explicit migration rather than implicit adoption.

This removes the candidate's dependency on temp-file rename,
directory rename and directory-fd fsync during publication. The actual
full engine and receipt files still run on the controlled host fixture;
directory enumeration, complete bounded target RAM, physical card
power-loss and target firmware/runtime qualification are not established.

## Read-only lifetime observation through the native journal

The host-only `observer_full_fat_history.cpp` verifies a disconnected
copy of a disposable PGFD v2 world with the exact compiled writer profile
and source revision. An operator provides the independent world UUID,
requested seed and cadence. It uses the real full archive semantic
decoder, rebuilds the committed retired-death index in explicitly external
scratch, and verifies the actual checkpoint-bound journal using the same
runtime verifier without quarantine. A non-degraded positive-tick
checkpoint is required. The copy is never modified by the reader.

`lab/observatory_full_fat_history.py` invokes that trusted verifier and
passes only the admitted ordered attempts into the existing Pixel
lifetime query, including mandatory source checks and actual living/resident/retired
Pixel identity and death reconciliation against the decoded checkpoint. It repeats verification before releasing the result.
Representative invocation (compile the verifier with the exact writer
profile, including the writer's PG_SOURCE_REV):

```sh
python3 lab/observatory_full_fat_history.py COPY 3 \
  --verifier /path/to/observer-full-fat-history \
  --world-id UUID --seed SEED --cadence CADENCE --table timeline
```

The controlled host integration fixture creates actual 3+3 tick native
history, exercises the real mortality and retirement owner for one controlled
near-death Pixel, queries and renders its actual retired history and a
living Pixel, checks the source copy is byte-for-byte unchanged, and refuses foreign UUID/seed, missing
Pixel, rewritten manifest/receipts, and a torn newer slot. It does not
claim live-card support, official admission, cryptographic attestation,
or complete lifecycle source coverage. No hardware or long run is
started by observation.

## Authenticated native Pixel history page

`lab/observatory_authenticated_history.py capture-native` invokes the
verified offline native reader before signing the exact bounded page
bytes with the already supported private capture key. The native scope
is distinct from the ordinary host scope, so a host-view request cannot
accept a native page accidentally. The viewer explicitly chooses
`view --native` and pins the independent world UUID, Pixel, checkpoint
tick, exact PGFD digest, offset and limit. The same HMAC covers scope and
page; neither an unsigned page nor a mismatched request is rendered.

The actual retired-Pixel fixture exercises both operator command-line
entry points and rejects wrong key, digest, Pixel, page offset and host
scope. Source copy remains unchanged. This is isolated operator-controlled
capture and viewing, not device attestation, encryption, live relay or
public deployment.

## Explicit operator runtime entrypoint

`tools/lab_full_fat_engine.cpp` connects the same actual full-profile FAT
runtime, checkpoint, immutable journal and retirement owners to an operator
command. It is not the legacy firmware or a hidden simulation scheduler.
Compile it with the exact unified profile and explicit approved parameters;
create requires a dedicated empty directory, independently supplied UUIDv4
and creation time, requested seed and cadence. Advance requires the same
bindings and an explicit forward target within one annual segment. It
restores the actual committed state, reconciles retirement and executes the
existing segment writer; status reports the reread durable generation.
A host directory lock excludes cooperating concurrent writers. No creation
or overwrite on a mismatched identity or existing directory, no implicit
Genesis on failed resume, and no future attempt quarantine for a rejected
backward target. The independent read-only observer can read the resulting
committed Pixel history. Controlled qualification uses separate processes
for creation and two three-tick segments, interrupted attempts, invalid
identity/seed/target, lock contention and verified viewer evidence.

This enables the isolated disposable host/VFS operational path only.
The official firmware profile intentionally remains disabled; target
portability, memory, physical-card recovery and D11 gates remain separate.
