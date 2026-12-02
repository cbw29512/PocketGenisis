# Observatory durable archive

Host-only log for one experimental binding. It is not PGHS, not a canonical checkpoint, and not certification that history is all-time. `all_time` stays false. The gap identifiers in `docs/ENGINE_GAP_CHECKLIST.md` stay unavailable.

## Files

A directory contains `manifest.json` and `segments/00000001.pgob`, `segments/00000002.pgob`, and so on.

- Segment schema: `pocketgenesis.history.segment.v1`.
- Manifest schema: `pocketgenesis.history.manifest.v1`.
- Magic and layout are not PGHS (`0x53484750`). Nothing in `core/` or `storage/` reads these files.

Each commit seals one new segment and does not append to an earlier file. That is the rotation. A later commit can advance the cursor, including across a stretch with no new births or deaths, and the earlier segment bytes stay identical. A deceased Pixel remains reachable from the replay of every sealed segment.

A segment is written to a temporary file, fsynced, read back, and published with `link`. An existing segment file cannot be replaced. The manifest is the resumable cursor: it is written to a temporary file, fsynced, read back, and renamed over `manifest.json`. A segment that is not named by the manifest is not history. If that file's bytes are exactly the next commit, the next commit adopts it. If they differ, the commit fails and leaves the file in place. A CRC mismatch on a listed segment fails the open and does not delete the file.

Replay appends events and gaps in manifest order, then restores the pixel dossiers, census, and cursor from the last segment. Restoring recomputes `name_v1` only when the existing naming rule already allows it. A restored journal still exports `pocketgenesis.history.v1`.

## Needs ChatGPT sign-off

This directory must not be treated as the engine's death archive or as the certified all-time aggregate. Closing `disk_backed_all_time_aggregation` or `external_retired_death_import` requires an engine-side contract. Until then the observatory keeps those rows unavailable and does not import PGHS.
