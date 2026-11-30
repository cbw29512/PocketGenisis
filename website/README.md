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
