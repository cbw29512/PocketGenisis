# Historical observatory queries

Owner direction: the entertainment is the actual history. Read-only queries over completed bounded experimental runs now reuse the existing validated observatory snapshot. The CLI in lab/observatory_history.py rebuilds from original evidence; it does not control or mutate the simulation. Query results retain the supplied world UUID and verified history horizon.

## Data and semantics

- Pixel identity, parents, birth/death tick, last recorded location, attributable Hall records and building contributions come from existing validated data. Child IDs derive from recorded parents. A death code must be one of the existing six and individual counts must equal the world summary. Unknown codes are rejected, not mapped to a familiar cause.
- A historical interval uses an end-of-tick cohort: alive at end of start tick, then followed through end of end tick. Birth at the start is included if still alive; death at the start is excluded; death at the end is counted. New identities during the interval include fatal deliveries and are not claimed to be live births.
- A temporal cohort is NOT the survivor list of a named disaster. Disaster casualties/survivors remain null until authoritative event footprints, affected identities, exposure and linked death evidence exist. Never infer a cause or a past location from temporal coincidence.
- This CLI supports the existing completed bounded-run snapshot input, not the segmented active 10,000-year run. Full segmented evidence requires checkpoint-aligned prefix verification and indexed durable queries. No web deployment or live API in this change.

## Qualification

Tests cover lifetime retrieval, children, exact cohort boundaries, absent identity, invalid interval, unknown death code, death cause reconciliation and lack of causal disaster attribution. Existing host test discovery includes test_observatory*.py. CI execution pending. Before wider deployment, qualify world identity binding, committed segment checksums, indexed archive queries, casualty attribution, and observer noninterference. Preserve actual records; never invent unavailable history.

## Local live query

`python3 lab/observatory_pixel_query.py RUN_DIRECTORY PIXEL_ID --live` pins the current published archive checkpoint, checks its envelope CRC and run identity, and uses the existing bounded selected-evidence reader at that exact tick. It excludes later uncommitted segments and does not lock or mutate the simulator. The result identifies the pinned checkpoint and explicitly distinguishes envelope validation from semantic restore and full genealogy auditing. This is a local read-only adapter, not public hosting or proof of long-run recovery.

`python3 lab/observatory_live_world.py RUN_DIRECTORY` reads the latest committed experimental world summary from existing segment statistics and reconciles its population and death totals with the published checkpoint. Metrics are exact decimal strings. Final unified qualification independently checks the existing runner's FNV-1a digest and archive cause totals. Neither query implies public deployment or full long-run certification.

The local summary can also be atomically exported with `python3 lab/observatory_live_publication.py RUN_DIRECTORY OBSERVER_DIRECTORY/world.json --world-id UUID`. Reuse a stable UUID for the same experimental run. The destination must be outside the run directory; a different revision, source identity, regressive tick or conflicting same-tick content is rejected. Identical retransmissions are no-ops. This remains local experimental publication, not an official public world.

`python3 lab/observatory_live_map.py RUN_DIRECTORY` provides the actual current living Pixel and structure positions, not a reconstructed historical location. It validates terminal sample manifests and the checkpoint census while preserving continuous prefix identity. Terrain and color classification are explicitly unavailable in this projection; full historical audit and public rendering remain separate.

Unified map evidence version 1 includes physical surface and water-body identity at segment origin (not current stocks), and exact Elecrow status label, RGB565 and simultaneous flags on actual Pixel samples. Older evidence remains explicitly unavailable; the reader does not infer missing state.

The live JSON publication now uses schema 3 and includes the current map and summary from one pinned checkpoint. `python3 lab/observatory_live_html.py RUN_DIRECTORY OBSERVER_DIRECTORY/world.html --world-id UUID` renders a separate local read-only experimental preview. This preview has a fixed one-pixel status map and inspection tables, not public hosting, physical-device acceptance or complete historical browser navigation.

Local browser navigation: `python3 lab/observatory_local_browser.py RUN_DIRECTORY --world-id UUID` binds only 127.0.0.1:8765. The world page links living Pixel IDs and permits lookup of recorded deceased IDs. Parent/child and evidence-page links preserve the selected checkpoint tick; only bounded read-only queries are admitted. This is a trusted local diagnostic, not an authenticated public relay; do not expose it with a reverse proxy. Browser access can still use host CPU and disk; observer-on/off performance qualification remains required.

### Physical trade in Pixel timelines

The segmented lifetime timeline includes completed, balanced food-for-water
receipts from the existing farm-work writer. It links the executing worker,
the actual barter partner and the recorded source/destination council chairs
when bilateral authority is present. If the partner is also the destination
chair, both roles refer to the same receipt, not two events. Routine farm
tasks and the apprentice named on a trade receipt do not produce trade links.
Legacy farm work without barter fields supplies no trade evidence. This
projection does not replace the separate council and aggregate trade audit.

### Observed affiliation changes

The lifetime timeline reads verified polity census frames and shows actual
changes to the Pixel's recorded polity, anchor or affiliation source. Start
and restart snapshots are not new events. Missing segments break continuity;
membership is never inferred across the gap. Removal at death is left to
the authoritative death record, not presented as a voluntary departure.

### Retired deaths in the live unified viewer

Live Pixel queries reconcile the checkpoint's committed retired-death prefix
against the immutable on-disk archive, using its ordered fingerprint and
cause totals. The selected Pixel's retired tick, cause and event reference
must agree with the timeline. Missing or inconsistent committed archive
data is refused. Files beyond the checkpoint's prefix are not yet
committed. Older pinned pages do not display a death after their horizon.
This check is local evidence reconciliation, not authentication or a full
semantic restore; historical queries given only a tick still verify their
CSV evidence without claiming disk-archive verification.

### Private authenticated history delivery

Use `lab/observatory_authenticated_history.py capture RUN_ROOT` to produce
one signed experimental timeline page and `view` to render the page only
after verifying it. Both require a private 32-byte key file, world UUID,
Pixel ID, and matching page bounds. The viewer also requires the expected
checkpoint tick and decimal checkpoint digest from the trusted operator
(e.g. the pinned `--live --checkpoint-digest` query). The expected identity is
not learned from the message under verification. The capture host checks
the committed archive before signing; the detached viewer does not need
access to simulation files. The key authenticates the trusted capture
host, not the device. Use a private channel; this is not encryption, a
public listener, or official firmware/world support.

### Independent retired death reconciliation

Unified qualification streams the complete committed retired death prefix
against the earliest Pixel death receipts in archive order, including
same-tick deaths. It requires exact identity, tick, cause and event
reference, verifies the disk prefix hash and cause totals, and counts the
unretired tail separately. Matching summary counters alone are not sufficient.
An archive file published beyond the pinned checkpoint is not considered
committed. This checks death coverage, not the completeness of every other
lifetime event family.

### Paid implement work

A Pixel's timeline includes actual local implement crafting and repair from
the committed material-work receipts. Both spend stone and establish or
restore tool durability; no milestone is inferred from routine tool use or
garment output alone. The timeline and economy audit share the same
transaction checks. The individual timeline does not replace stock replay.

### Independent guardian-history reconciliation

Unified qualification replays the guardian receipt chain against the
actual Pixel lifecycle and full boundary samples. The previous guardian
must match the last committed assignment, the replacement must be alive,
and the prior caregiver and biological parents must no longer be alive.
The audit verifies every sampled guardian and the final death record,
including a child whose history is later retired. Missing, duplicate or
forged transitions cannot be hidden by a matching aggregate count.

Version-one care receipts record the pre-advance world clock. The audit
applies them to the following step before its lifecycle observations,
including care at a restarted segment's origin. It retains only the
living census, never an unbounded lifetime list. This checks recorded
guardian transitions, not every daily care transaction.
