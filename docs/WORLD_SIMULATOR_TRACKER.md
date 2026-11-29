# World simulator execution tracker

Authoritative requirements: [MVP](MVP.md), PX-01–52 and PB/OBS gates. This is a rolling implementation ledger; do not remove unresolved requirements. "Candidate" is not production-qualified. Current work on draft PR #8, feature/nucbox-simulation-lab. Existing Elecrow world untouched.

| Workstream | Requirement | Evidence / state | Next acceptance work |
|---|---|---|---|
| Fixed clock and historical accuracy | PX-17,41–44 | NucBox lab, historical_audit.py; paired 100-year runs, regional stats; CI passed at ebf184d | Baseline vs single-policy comparisons; 32 seeds and holdouts, developmental stage measures, real reference ranges |
| Permanent storage and recovery | PX-16,37,49, PB gates | Existing alternating checkpoints; host archive retirement prototype | Integrate external archive with FAT checkpoints; identity beyond 512; crash recovery, capacity, backups, 72h+ physical soak |
| Individual motivations, memory and skills | PX-01–09,34–39,46 | Utility and aptitude candidates; mortal farming candidate | Actual skill and memory state, relationships/emotions, inheritance, local arbitration; reconcile learning proximity |
| Prehistoric economy | PX-10–15,19–29,45 | Survival, care, wildlife, farming, storage and shelter candidates | Real tools, personal inventories, labor and physical carrying, seasons, multi-generation cultivation, diverse food sources |
| Technology | PX-15,31,40–41,45,47 | 126-node design catalog, validated dependency-loss/rebuild model | Actual learned knowledge holders, bounded local production qualification, alternate paths, physical re-demonstration and persisted loss events |
| Natural hazards | PX-27,48 | Isolated exceptional-falls candidate; finite meteoritic material and local stock loss | Real collection and use, physical impact, climate and ecosystem consequences; calibrated event rates |
| Infrastructure | PX-13,29,32,47 | Actual building events/services, shelter wear candidate | Maintenance, ruins, repair scheduling, local workers, capacity and demand |
| Ecosystem | PX-10–14,23–28,32–33,52 | Regional resources, wildlife/fish, soil and hydrology candidates | Species history, plant dynamics, adaptation, extinction, disasters, climate, marine systems |
| Society and long-horizon technology | PX-29–32,38–41,52 | Roadmap only for most systems | Language, relationships, beliefs, culture, education, institutions, governance, economy, diplomacy, conflict, scientific/industrial/space capability chains |
| Statistics and world museum | PX-37,49,51, OBS | Lab world/Pixel/discovery/building/service/fall/region CSV; historical reconciliation | Durable causal event index, lifetime counters, extrema, regional/settlement stats, species/technology histories, archival queries, read-only UI |
| Individual observatory | PX-50, OBS | Initial evidence reader work in this PR | Indexed permanent world-scoped identity lookup, favorites, map tracking, family tree, real contributions and linked legacy, names, notifications and device/browser UI |
| Deployment and longevity | PX-18,42,43, PB gates | Lab CPU runs and prior disposable Elecrow checks | Physical integrated storage/recovery and performance; accuracy over population; no official founding or reset without approval |

## Governance
- Each new capability has state/schema, mechanism, physical/knowledge prerequisites, time/effort/material costs, provenance and tests; evidence before claiming implementation.
- Prioritize archive and identity continuity, then actual prehistoric actions and knowledge/skill transfer, while expanding observer access to existing evidence.
- Read current MVP, tracker and exact PR head before work. Update tracker and evidence on each substantive development batch; do not close gates for design-only models or CI alone.
- Preserve existing NucBox services. No variable biological clock. No outcome-directed rescue, fixed era schedules, forced research or arbitrary progress bonuses. Observer is read-only; actual history is not Pixel knowledge.
- Existing public observatory and official launch requirements are not superseded except where explicitly stated in MVP. No new numerical rarity/pacing balance approved by this tracker.
