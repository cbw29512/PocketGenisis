# PocketGenesis public observatory — MVP preview

## Definition of done
- Responsive Home, Alive & Thrive, In Memoriam, Hall of Fame, World Chronicle and stable individual profile routes.
- Shared Pixel card renders living/deceased state, birth/current stats, activity, achievements and discoveries.
- Read-only, deterministic display of a validated versioned snapshot. Test data always explicitly identified. No official live world claims.
- Search and sorting, keyboard navigation, memorial cause and age at death, mortal-only Hall of Fame with ties.
- No dependencies, credentials, visitor simulation control or changes to firmware.
- Public release remains blocked on authoritative committed snapshots, durable archive and validated gateway (issue #11).

## Schema and state
`data.mjs` supplies an explicitly synthetic fixture; `model.mjs` validates the snapshot and derives indexes/rankings. IDs and ticks are decimal strings scoped by world UUID. Attributes are birth/effective pairs, nullable for unavailable measurements. All achievements and discoveries reference dated events with subject IDs; learned knowledge is not credited as invention. Dead citizens retain final observed tick and death cause. Current living activity is observed, not simulated by the site. Unknown event history is represented by null, distinct from an empty list. The demo snapshot is immutable by convention; navigation/filter state lives exclusively in the browser.

## Run
From repo root: `python -m http.server 8080 --directory website`
Open http://localhost:8080. Test: `node --test website/model.test.mjs`.
Hosting is intentionally not configured. A production publisher must validate committed snapshots, world identity, provenance, historical completeness, and stale status before enabling real data.

## Follow a disposable test civilization locally
Requires profile-frame firmware from PR #22 and an active PlatformIO log for **one boot only**. Do not reuse a world UUID across resets. Keep the device monitor running; the gateway never opens the serial port. From repo root:
```powershell
$world = [guid]::NewGuid().ToString()
python -m website.trial_gateway "C:\path\to\one-boot-serial.log" --world-id $world
```
Open http://127.0.0.1:8080 and select **Follow local test world**. This serves only allowlisted assets and one read-only JSON endpoint, on loopback. It is not an internet server. The browser polls every five seconds; device snapshots are still reported on the firmware's minute cadence. A snapshot read from existing backlog is not fresh; an advancing subsequent frame is required. If no advance is observed for three minutes, the last snapshot is marked stale. A detected reboot or changed historical identity blocks further updates until a new session. The diagnostic limit remains 128 total recorded people. No complete achievement journal, official world persistence or production sync is provided here.

## Awards showcase
The homepage features the previous completed simulated year's Pixel of the Year, oldest living mortal, most recorded first discoveries, longest completed lifespan, most accomplishments, and family legacy. The Hall of Fame adds current effective attribute leaders and a searchable, paginated archive of all completed award years. All winners link to the same permanent Pixel profile. Founders are excluded from mortal honors. Ties share awards.
Annual MVP rule: one point per distinct recorded achievement or first discovery credited to a mortal within the half-open interval [year start, next year start); deceased contributors remain eligible. No award if records are incomplete or there are no qualifying contributions. This equal-event scoring policy is provisional, not an approved measure of social impact. Current trial discovery leaders are explicitly limited to recorded evidence; no fabricated events. Awards are projections, not yet durable award events; official annual award archival and broader professions require complete source journals and a versioned award policy.

The museum now derives career totals and includes annual honors and supporting events on individual biographies, including deceased honorees. It indexes completed years in one pass; empty years are not allocated. Only 12 award years are rendered per page. These remain calculated honors from the available journal, not immutable award records; official archival needs a versioned scoring policy and durable snapshots.
