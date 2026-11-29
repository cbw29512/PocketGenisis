# World simulator execution tracker

Authoritative requirements: [MVP](MVP.md), PX-01–53 and PB/OBS gates. This is a rolling implementation ledger; do not remove unresolved requirements. "Candidate" is not production-qualified. Current work on draft PR #8, feature/nucbox-simulation-lab. Existing Elecrow world untouched.

| Workstream | Requirement | Evidence / state | Next acceptance work |
|---|---|---|---|
| Fixed clock and historical accuracy | PX-17,41–44 | NucBox lab, historical_audit.py; paired 100-year runs, regional stats; CI passed at ebf184d | Baseline vs single-policy comparisons; 32 seeds and holdouts, developmental stage measures, real reference ranges |
| Permanent storage and recovery | PX-16,37,49,53, PB gates | Existing alternating checkpoints; host archive retirement prototype; integrated bounded archive-aware replay candidate f08a52c | Verify full integrated replay fixture beyond 512 lifetime identities; integrate external history into versioned checkpoint and atomic segment retirement; FAT recovery, capacity, backups, 72h+ physical soak |
| Individual motivations, memory and skills | PX-01–09,34–39,46 | Utility and aptitude candidates; mortal farming candidate | Actual skill and memory state, relationships/emotions, inheritance, local arbitration; reconcile learning proximity |
| Prehistoric economy | PX-10–15,19–29,45 | Survival, care, wildlife, farming, storage and shelter candidates | Real tools, personal inventories, labor and physical carrying, seasons, multi-generation cultivation, diverse food sources |
| Technology | PX-15,31,40–41,45,47 | 126-node design catalog, validated dependency-loss/rebuild model | Actual learned knowledge holders, bounded local production qualification, alternate paths, physical re-demonstration and persisted loss events |
| Natural hazards | PX-27,48 | Isolated exceptional-falls candidate; finite meteoritic material and local stock loss | Real collection and use, physical impact, climate and ecosystem consequences; calibrated event rates |
| Infrastructure | PX-13,29,32,47 | Actual building events/services, shelter wear candidate | Maintenance, ruins, repair scheduling, local workers, capacity and demand |
| Ecosystem | PX-10–14,23–28,32–33,52 | Regional resources, wildlife/fish, soil and hydrology candidates | Species history, plant dynamics, adaptation, extinction, disasters, climate, marine systems |
| Society and long-horizon technology | PX-29–32,38–41,52 | Roadmap only for most systems | Language, relationships, beliefs, culture, education, institutions, governance, economy, diplomacy, conflict, scientific/industrial/space capability chains |
| Statistics and world museum | PX-37,49,51, OBS | Lab world/Pixel/discovery/building/service/fall/region CSV; historical reconciliation | Durable causal event index, lifetime counters, extrema, regional/settlement stats, species/technology histories, archival queries, read-only UI |
| Individual observatory | PX-50, OBS | World-scoped JSON biography reader and fixtures; lab CI passed at a4e95abd | Durable indexed live/archive access, favorites, map tracking, named identities, real work totals and linked legacy, notifications and device/browser UI; lab reader supports ID, lineage, sampled attributes and attributed events already |
| Deployment and longevity | PX-18,42,43, PB gates | Lab CPU runs and prior disposable Elecrow checks | Physical integrated storage/recovery and performance; accuracy over population; no official founding or reset without approval |

## Governance
- Each new capability has state/schema, mechanism, physical/knowledge prerequisites, time/effort/material costs, provenance and tests; evidence before claiming implementation.
- Prioritize archive and identity continuity, then actual prehistoric actions and knowledge/skill transfer, while expanding observer access to existing evidence.
- Read current MVP, tracker and exact PR head before work. Update tracker and evidence on each substantive development batch; do not close gates for design-only models or CI alone.
- Preserve existing NucBox services. No variable biological clock. No outcome-directed rescue, fixed era schedules, forced research or arbitrary progress bonuses. Observer is read-only; actual history is not Pixel knowledge.
- Existing public observatory and official launch requirements are not superseded except where explicitly stated in MVP. No new numerical rarity/pacing balance approved by this tracker.

## Blocker clearance ledger — 2026-11-28
- Biography evidence reader: implemented; lab CI passed at a4e95abd (unit fixtures and generated founder record). Scope is completed/capacity-stopped CSV runs only; no live device query or full lifetime action counters yet.
- Integrated archive replay: f08a52c adds validator propagation through existing construction/storage/farming/livestock path and explicit external-history restore plus bounded replay against verified index. Fixture advances 120 ticks beyond 512 lifetime identities. Host CI pending at this revision. Production checkpoint remains strict; no external save publication, actual retirement or migration activated. Next: verified archive-bound integrated codec and atomic retirement, then physical FAT qualification.

## Integrated archive checkpoint candidate
- Prior integrated replay candidate: host and lab CI passed at 3d2bddf; Elecrow run cancelled, not a physical qualification.
- PGIA separate disposable envelope in storage/integrated_archive_checkpoint.hpp binds UUID, creation metadata, integrated schema/rules, generation, external record count and deterministic fingerprint of serialized historical records in ID order, plus CRC. Existing PGCI/PGID formats unchanged. Fingerprint is accidental-corruption detection, not cryptographic authentication.
- storage/integrated_archive_retirement.hpp prepares a replacement checkpoint only after an independently verified new index contains all previous records unchanged and exact resident death records. Source integrated state stays untouched. Fixture at 144dceb checks full roundtrip, foreign UUID, altered/missing history, corruption, exact retirement and unchanged source. Exact new CI pending.
- Next blocking implementation: isolated POSIX adapter for new envelope with self-describing archive prefix loading, inactive-slot publication/readback, exact generation transition verification and interrupted retirement recovery, then bounded FAT adapter and hardware power-cut/long-run qualification. The new codec is not yet a committed disk transaction, live archival scheduler or production migration.

- PX-53 added: complete authoritative world, civilization and all committed history prefixes must survive one consistent checkpoint generation. The PGIA candidate currently serializes implemented integrated state, not future society systems or full event history; each new mechanic must qualify persistence before production activation. Portable backup, transaction recovery and physical validation remain open.
