# Garden of Eden runtime and persistence contract

Status: implementation contract for the isolated `lab/full-engine` and Elecrow Genesis Trial profiles. No live world is changed by this work.

## Objective

Integrate the existing Garden policy into the authoritative integrated tick. The Garden is a small, visible sanctuary at the upper-left edge of the map. The two Founders remain there as immortal Watchers; their mortal offspring are protected until adulthood, then leave through an actual legal land move. The Garden records knowledge first discovered by mortals without making the Founders researchers or active knowledge holders.

This is an integration of existing primitives, not a second simulation engine. Do not call `garden::step(World&)` from the integrated tick: it advances a separate World tick and omits the integrated economy, ecology, construction and research sequence.

## Canonical state schema

1. `integrated::State::garden` stores a dedicated Garden runtime state:
   - Existing `founder_policy::Sanctuary`: `x,y`, fixed 1x1 `columns,rows`, and `phase` (`founding`, `observing`, `repopulating`).
   - A bounded pending-child queue of stable Pixel IDs and adulthood ticks. Its capacity is derived from the approved 18-year childhood and the active gestation duration; it is not a population cap.
   - `next_birth_id` and `archive_count_seen` cursors, both required to equal the authoritative World counters at a committed tick.
   - No resident-count counter and no mutable copy of occupancy.
2. `discovery::State::founder_archive` is a `discovery::Mask` bitset. A bit is added only when a mortal successfully makes the first recorded discovery of that technology. It is monotonic and is not cleared when the last mortal holder dies.
3. Existing `World::founders`, `World::descendants`, pregnancies, death archive, and `discovery::State::holders/communities/first` remain authoritative. Do not duplicate people, parentage, active knowledge, or history in Garden state.
4. The observation is derived at render time: actual Founders in the footprint, living mortal descendants in the footprint, their sum, current phase, and the names represented by `founder_archive`. Occupancy is never persisted as a counter.

## Creation and geography

- On accepted world creation, choose the row-major first land tile at the upper-left edge that has at least one adjacent walkable land exit. The selection is deterministic, uses no RNG, and fails creation if no valid site exists.
- Set the sanctuary to that 1x1 tile and place both Founders there. Clear its initial extractable stocks and suppress future natural renewal there. It is not a resource source, settlement, or building.
- The tile must be land under the active physical-surface rules. Do not place a Pixel on river, lake, or ocean.
- Existing map geometry and all other founding resources remain unchanged.

## Authoritative tick behavior

- Use the existing integrated tick exactly once. Pass the existing Watcher protection path and `MortalParentAdmission` into `detail::step_world_observed`; do not add a second clock, RNG stream, or population loop.
- Founders remain protected Watchers from survival actions, disease, mortality and ordinary work. Existing Founder-born minors retain their separate protection until adulthood. While physically inside the footprint, their hunger and thirst meters remain at zero.
- Any infant physically inside the footprint receives the same food-and-water abundance, regardless of parentage. Protection is location-derived, not stored as an occupant list.
- Ordinary reproduction admits mortals only.
- Protected occupants do not accrue hunger or thirst, consume food or fresh water, request paid care for those needs, or accumulate starvation/dehydration exposure. The meters are reset to zero; no artificial tile stock, resource counter, or free-care transaction is created.
- This is needs protection, not blanket immunity: other non-infant mortals inside Eden retain ordinary survival and mortality. Infants outside Eden retain ordinary needs and care. The existing Founder-born minor lifecycle protection remains separate.
- No resident inside Eden may start or advance research, or receive archive or peer teaching. An experiment pauses while its researcher is inside and resumes after leaving; it is not abandoned merely for being in Eden. Outside the footprint, normal research and teaching rules apply.
- Detect newly issued Pixel IDs using `next_birth_id`; register only actual living children of Founder IDs 1 and 2 in the bounded pending queue. Do not scan the entire population each tick.
- On the first adult tick while still in the sanctuary, move the Pixel one legal land step outside the footprint using the existing movement primitive, then remove its queue entry. No teleport, water placement, forced death, or deletion. If no legal exit exists, fail the tick closed.
- Run the full reproductive-candidate census only after a birth, death, or simulated-year boundary. This avoids a population-wide scan on every tick while retaining the existing eligibility definition.
- Existing integrated mortality policy remains authoritative for mortal descendants; do not substitute the standalone Garden's provisional mortality policy.
- Sanctuary stock renewal is suppressed through the existing terrain-renewal policy. Protected occupants do not debit finite stocks, so abundance requires no stock creation. Do not create food, water, materials, or synthetic care transactions.

## Garden phases and Founder gestation

- `founding` becomes `observing` once at least twenty viable mortal descendants exist. This is a transition threshold, not a population cap.
- `observing` becomes `repopulating` when fewer than twenty living mortal descendants remain eligible to reach or remain in reproductive adulthood, using the existing age and health eligibility census with an explicit target of twenty. Pending gestations reserve their future births when deciding whether another Founder gestation is needed.
- While `founding` or `repopulating`, use the existing deterministic 600-tick Founder-gestation opportunity and existing pregnancy-capacity checks. Never schedule a second Founder pregnancy while one is active.
- Do not schedule Founder pregnancies in `observing`. Existing pregnancies resolve through the normal lifecycle path.
- Preserve all mortal births, deaths, descendants and archive records. There is no forced minimum population, replacement quota, or hard cohort limit.

## Founder knowledge archive

- Add the archive bit only after a successful mortal first-discovery transaction. Failed attempts, teaching, rendering and event titles do not create archive entries.
- Archive bits survive holder loss and rediscovery. They are historical memory, not active research ownership, a global unlock, or an automatic technology benefit.
- A later teaching transaction may transfer an archived technology to an eligible nearby mortal outside the sanctuary at its existing entry level, subject to prerequisites and the existing teaching cadence. A learner inside Eden cannot receive archive teaching; mortal-to-mortal teaching is also blocked when the learner is inside. Outside teaching remains unchanged.
- The Founder remains an archivist, never a researcher in Eden. Record successful teaching source and learner in research evidence.
- The Eden panel reads this explicit archive mask, not a guessed union of current holders or a generic world discovery counter.

## Persistence and rules identity

- Add a dedicated, fixed-width Garden checkpoint component with magic, component version/rules, world seed/tick context, sanctuary coordinates/footprint/phase, pending-child IDs/adulthood ticks, both World cursors, exact-length validation and CRC.
- Add `founder_archive` to the explicit research-state codec and bump that component's version/rules and identity.
- Include the Garden component identity and Garden mechanic bit in the full checkpoint profile/rules identity. Sanctuary behavior changes bump the Garden component rules identity; old full checkpoints must fail closed as unsupported; never reset or silently migrate an existing world.
- Decode into scratch, validate the entire integrated state, then install atomically. Checkpoint/restart must preserve sanctuary, phase and archive exactly.

## Validation and acceptance

- Deterministic site selection, land/exit validation, no RNG consumption, stock clearing and no sanctuary renewal.
- Founder protection and location across survival, disease, mortality, economy and research; no Founder discovery or work.
- Founders inside Eden and unrelated infants inside Eden retain zero hunger/thirst without resource debit; an infant outside and an adult inside follow ordinary needs.
- Research cannot start or progress inside Eden; active experiments pause and resume outside. Archive and peer teaching cannot grant technology to a learner inside Eden; outside research and teaching remain eligible.
- Founder offspring remain protected through childhood; adult departure is one legal land step and never enters water.
- Founding/observing/repopulating transitions, 600-tick scheduling, no duplicate pregnancy, capacity refusal and restart parity.
- Archive is added only by first successful mortal discovery, remains after holder loss, rejects invalid mask bits, and does not make a Founder an active holder.
- Garden panel and map marker are read-only, show actual occupancy and archived names, and do not change tick/RNG/state.
- Full host suite, golden/replay, full checkpoint round-trip and corruption rejection, exact-head Elecrow compile. No firmware upload or official-world mutation as part of this branch.

## Boundaries

The one-tile footprint and twenty-viable-mortal transition threshold are MVP presentation/phase rules, not carrying capacity. The existing genderless two-parent conception rule is retained: no sex field, distinct adult parents, existing local matching, fertility and gestation constraints. Twenty eligible adults can form ten disjoint pairs, but conceptions remain probabilistic. The Garden produces children through gestation; it does not create instant adults. No new technology catalog, world-event probabilities, mortality coefficients, population target, or calendar-based era effects are introduced here. The separate public lifetime archive/website remains governed by issue #11 and PB-05.

## Sanctuary climate projection

The canonical footprint defines a local 22 C (220 tenths Celsius) eternal-spring microclimate, a provisional comfort value. It applies to the tile itself, regardless of occupant age or identity, latitude, elevation or calendar season. Adjacent tiles keep ordinary climate. The observer calls the shared read-only tile climate query; no new saved state, RNG draws, population scans or resource production. This projection does not yet alter authoritative temperature exposure, terrain generation or regional weather. Tests cover all four seasons, extreme elevations, adjacent tiles, disabled and invalid footprints.

## Location-boundary audit

Population rules version 4: after dependent movement, reapply needs protection to infants now physically inside Eden before mortality. The standalone Garden boundary no longer ejects unrelated infants solely because of parentage. Integrated research, construction, storage, and farm work reservations propagate the same optional sanctuary pointer; paused research must not reserve work or freeze outside economic work. Legacy profiles with no footprint retain their existing behavior. This is not a change to birth timing, fertility, climate exposure or research probability weights.

## One-way sanctuary boundary (population rules 5)

Eden admits no ordinary inward movement from outside. Initial placement and legitimate births inside are not movement; any infant already in the footprint receives abundance regardless of parentage. After a Pixel leaves, it cannot re-enter through ordinary travel, pathfinding or dependent following. Founder offspring still depart at adulthood; the full checkpoint validator continues to reject adult Founder offspring inside Eden. The movement transaction borrows the canonical footprint and releases it at scope exit, with no new saved occupancy or departed-person list. The standalone Garden uses legal movement rather than teleporting coordinates and rejects displaced protected children instead of silently placing them back. This replaces the earlier entering-infant regression: outside infants cannot enter to acquire abundance.


### Dependent transport boundary

Infant care transport is treated as movement and must pass the same one-way footprint gate as walking. A caregiver already inside Eden cannot carry an outside infant into the sanctuary through a direct coordinate assignment. An infant already inside may still be carried outward; the movement rule blocks only outside-to-inside transitions. Both portable-resource and exploration care paths use the shared transport primitive.


### Eden exit route selection

Standalone Garden boundary enforcement tries all four adjacent exits in deterministic left/right/up/down order and selects the first reachable land tile. A blocked eastern tile (for example, ocean) must not halt adulthood departure when another legal land exit exists. If no adjacent land exit is reachable, the tick fails without teleporting the Pixel. Integrated departure already follows this multi-direction rule.


## Ultimate catastrophe fallback — owner clarification 2026-12-05

The original immortal Founders and their protected Garden are the intended exception when an extreme natural catastrophe destroys civilization outside Eden. Neither may be removed by such an event; resident protected offspring retain their existing sanctuary protection. Catastrophe effects do not restore the outside world, erase its history, or bypass lawful repopulation and departure. Use the existing founding/observing/repopulating transitions, gestation and capacity gates; do not add a catastrophe-only free birth or researcher. Subsequent mortal society can fail again. The founder fallback is an opportunity for continuity, not guaranteed recovery of technology, ecosystems or civilization. Future catastrophic executors must enforce sanctuary exclusion and test persistence with actual losses outside Eden; this text does not implement or enable catastrophic events.

## Owner clarification — December 5, 2026
Eden is permanently exactly one valid land tile. Both original immortal Founders and twenty mortal residents can occupy it together. Twenty viable mortals is the existing replenishment threshold, not a tile occupancy or global population cap. No footprint expansion, displacement, or artificial births to fill the tile. Preserve sanctuary abundance, founder exclusions, one-way departure and permanent identity. The divergent 3×3 demographic experiment is incompatible; port its compatible demographic mechanics without changing Eden geometry. The real founding-cohort regression explicitly checks 22 living occupants on the single tile and protected children's hunger/thirst meters. This clarification does not change the default runtime geometry.

## Owner decision — immediate Genesis and extinction-only recovery (2026-12-05)
This supersedes the earlier twenty-viable-mortal replenishment threshold and the requirement to wait through Founder gestation/childhood for the initial cohort. At explicit Genesis, create twenty randomized adult mortals (starting age 18) in a single deterministic creation transaction. At subsequent committed lifecycle boundaries, the Founders may create another cohort of twenty only when the actual living mortal census is exactly zero, excluding the two immortal Founders. A single surviving mortal, even an infant, elder, infertile or isolated Pixel, prevents intervention. No reproductive-eligibility trigger, topping up, or automatic population floor. Ordinary mortal conception, gestation and death remain unchanged. Eden stays permanently one tile. New adults begin without learned technology or assigned careers, with satisfied needs and legal land placement outside Eden; their origin is a Founder creation, not a recorded biological birth or invented childhood. Preserve world identity, time, actual resources, structures, prior deaths, genealogy and historical knowledge; do not reset or restore lost capabilities. Use the existing seeded randomness with a separate deterministic creation domain and never reroll a cohort to improve its prospects. This is a new versioned ruleset, not permission to mutate existing saves or deploy firmware.

### Implementation gate (proposed state schema, not yet activated)
Persist an explicit origin kind (ordinary birth versus Founder creation), actual creation tick, initial biological age offset, and unique generation/event identity. Existing stable Pixel IDs continue monotonically; do not use unsigned negative birth ticks or backdate events. Reconcile age calculations, genealogy, lineage, counters, archive records, observatory queries and checkpoint profile identity before enabling the new policy. Distinguish created adult arrivals from biological births in statistics, and reconcile living mortals = created mortals + live/fatal birth identities - mortal deaths under existing counting conventions. The transaction must reserve all twenty identities, slots, valid exits/placements and evidence before publishing; incomplete capacity or evidence fails closed, not a partial cohort. Evaluate extinction only after ordinary death/delivery/gestation reconciliation; no repeated cohort on resume or on a zero-population sample preceding a committed creation. Existing protected residents count as living mortals. Test exact initial cohort, random variation across seeds, no intervention for counts 1–19 regardless of reproductive eligibility, extinction recovery, no duplicate generation on restart, original founders unchanged, and preserved history/resource balances. Prior 25-year matrix and twenty-child founding test qualify the legacy gestational policy only, not this new design. Retain them as controls.
