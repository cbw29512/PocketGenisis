# Natural resource economy — PX-19 through PX-22
Owner direction 2026-11-27: tree cutting, gems, metals and mining are meaningful physical economic activities. They are not just automatic technology counters. Preserve existing initial-release boundary: differentiated resources and primitive material work are foundational; advanced extraction, refining, trade and industrial processing follow prerequisite-driven staged progression. Do not label those later capabilities complete or silently require space-era machinery for beta.

## Data and state
Existing Tile food/wood/water/stone are authoritative provisional local stocks. Wood presently means abstract accessible timber and existing construction/research debit it directly. Do not claim that this models a worker cutting a tree, carrying a log or milling lumber. Future forestry must distinguish standing renewable biomass from harvested timber without double counting; cut actual biomass, spend labor, transfer actual material into bounded carried/local storage and use that material for construction/fuel/tools. Regrowth depends on terrain, season and land use; occupied/barren land is not a universal forest. Avoid one object per tree on the Elecrow: compact tile stands/biomass and rendering derived from state. Allow clearance, deforestation, habitat changes, regrowth and eventual managed forestry. Track harvesting, regrowth, stocks and damage.

First isolated geography candidate reuses pinned FastNoiseLite terrain bytes and domain-separated existing SplitMix64 RNG, no new dependency. Initial tile stocks are scaled by biome; not active in current combined civilization. Mineral sidecar uses one dominant deposit per tile, uint16 remaining, uint8 mineral enum, uint8 discovery flag (4 bytes per tile, 24,000 bytes total). Kinds none/clay/copper/tin/iron/coal/gold/silver/gem; stone already exists. Provisional five-tile patches and biome-dependent weighted occurrence; grade/quantity independent integer seed. This is a compact fictional geology approximation, not a real geological model, ore inventory, guaranteed deposit catalog or final balance. Hidden until actual prospecting; no UI spoilers. Deposit kind retained after exhaustion, remaining can reach zero. Finite deposits never seasonally regenerate; clay modeled as finite here. Persist initial generated map, remaining and discovered flags/version, never reroll on load. No canonical schema changes in this probe. Do not apply the creation-only stock scaling hook twice or to existing saves.

## Mechanical progression
Primitive gather surface wood/stone/clay; learned tools allow efficient cutting/quarrying; actual exploration and prospecting reveal local deposits; knowledge/equipment/labor and safe access permit physical extraction; transport and storage bridge deposits and settlements. Raw ore is not refined metal. Smelting/refining consumes actual ore, fuel, suitable equipment and labor; alloying consumes constituent materials (copper+tin for bronze); metals support stronger tools/infrastructure. Gold/silver/gems can motivate trade, jewelry, culture and later specialized technical uses; no automatic monetary value or global buff. Trade and recycling transfer actual material, loss accounted; extraction can exhaust a site. No teleporting resources, free regeneration, fake discoveries or universal scripted era dates. Rare seams arise from seeded geography, not a loot timer or pity guarantee. Multi-mineral geology, shafts, accidents and industrial processes staged as technology advances.

## Tests
Current isolated host candidate tests biome differences, bounded valid hidden deposits, same-seed equality, changed seed, no live RNG change and explicit creation-only stock initialization. New CI pending. Next integrate terrain and renewal, qualify actual device and founders' viability, then actual forestry/material transport and local mining through shared work/knowledge/resource primitives. Tests must cover depletion, regrowth, no remote extraction, no double debit, actual transport/material input/output conservation, resource-scarcity-driven migration/trade, deterministic saved state and diverse seeds. Numeric coefficients provisional. No claim of mining or tree-cutting jobs implemented in this revision.

CI 46091527200 passed isolated terrain/deposit generation; seed42 all eight candidate materials present (mineral tile counts not extracted quantities). Next combined profile retains same geography at every tick. Natural stock growth/caps differ by biome, fractional rates distribute across 100 pulses, crop food suppression and developed wood suppression, finite stone/deposits unchanged. Actual resource transport above natural cap is preserved. New combined terrain tests pending; this does not yet implement timber biomass/worker actions or prospecting/mining. Existing default profile stays uniform for comparison.

Owner-confirmed PX-23: natural renewable stocks should regenerate over elapsed simulation time if ecological conditions permit. Existing terrain_renewal already grows food/water/wood with biome caps, seasonal rates and optional weather, suppressing timber renewal on developed land and wild food on fields. Reuse that mechanism; do not reset depleted inventory. Future explicit standing biomass, land-use restoration and soil fertility must be conserved and condition-dependent; regeneration rates differ per resource, with timber slower than wild food. Permanent mineral depletion and actual animal reproduction/connected recolonization remain authoritative. Validate abandonment/regrowth, continued overharvest, drought suppression, persistent depletion, no invented organisms or material. No new runtime in this clarification.

PX-24 owner direction: deeper mining may expose previously inaccessible finite geological layers, never generate replacement ore. Allocate bounded layers and total endowment at creation, retain discovery/access/remaining state, require actual depth-specific knowledge, equipment, labor and resources, and enforce a final maximum depth. Current single dominant surface Deposit remains a prototype; layered schema and access/extraction are pending. Do not multiply endowment by unlocking technology or resetting a shaft. Exact depths/counts provisional; align with existing technology roadmap.

PX-26 optional field nutrient accounting and moist fallow recovery; see SOIL_FERTILITY_CONTRACT.md. CI pending. Soil is recoverable capacity, not stock reset.

PX-33 requires each accepted new world to contain all essential modeled finite minerals and adequate accessible resource opportunity. Initial host qualification checks actual positive endowments at provisional minima, never modifies depleted deposits. Later depth/endowment budgets, habitat and technology sufficiency need qualification. No post-launch resource replenishment.

## Industrial environmental feedback and finite extraterrestrial resources
Owner direction: model cumulative land and water degradation from actual extraction, production, waste and advanced computing/automation operations. Separate usable physical resource stocks from environmental quality and contaminant burden. Specify integer units, spatial scope, sources, transport, natural attenuation and actual removal or containment. Preserve mass/resource accounting: recycling converts real recoverable stock with costs and loss; purification creates usable water from existing water, not from nothing. Environmental damage influences existing health, food and water availability and motivation through actual exposure. Mitigation requires deployed capacity, maintenance, labor or automation, energy and materials.

When accessible terrestrial resources become scarce or exhausted, off-planet resources are a potential supply path in the already approved advanced technology roadmap. Use the same finite endowment, discovery, access, extraction, processing, storage and transport semantics with stable location/body identity. Seed finite external deposits deterministically and preserve their remaining quantity; no replenishment by rediscovery or technology upgrade. Prospecting reveals existing endowment; extraction debits it; cargo moves through actual transport with accounted losses, costs and arrival. Only delivered resources enter destination inventories. No instantaneous global supply, guaranteed space mission or arbitrary scarcity trigger that bypasses prerequisites. Compare terrestrial restoration/recycling and external sourcing as alternatives or complements, based on actual capacity, economics and need. Logical schema direction only; no world map, resource ledger, transport or checkpoint changes yet.

### Planet-first endowments (owner direction 2026-12-12)

All modeled natural resources are created with the planet. Retained
technology reveals or makes accessible existing deposits; discovery cannot
create stock. Manufactured products still require real physical inputs and
labor. The unified profile now reuses the isolated advanced geology's
existing seeded natural endowments for petroleum, natural gas, uranium,
lithium and rare earths, in formerly empty patches only. The legacy eight
finite mineral types and their assigned quantities on the same candidate
seed are unchanged. Creation admission checks at least the existing minimum
of each of the 13 modeled finite natural categories on land. This is a
creation gate, not a runtime replenishment rule; later depletion is allowed.
The real ecology and founding-report codecs bind the new profile, and
regional evidence accounts for all new finite categories. No advanced
extraction, industrial production, new career or technological effect is
claimed from merely seeding the deposits. Existing comparison profiles
remain unchanged. No hardware or year-scale simulation started.

### Actual Ore Recognition and Prospector work

The unified runtime now admits the existing Ore Recognition catalog node
with Stone Tools as its research prerequisite and the existing provisional
simple-work research envelope. A healthy qualified mortal who personally
retains the technique may compete for a real local survey opportunity using
the shared work scheduler. Prospecting consumes one paid action per person
and tile per tick; the existing three-action survey primitive is shared
with the isolated mining experiment. No hidden mineral identity enters the
job offer. Completion reveals only one of the eight existing basic mineral
categories, or reports no basic ore. Specialized future deposits remain
hidden; survey never creates, extracts or replenishes a unit. Surveyed
empty tiles cannot be surveyed repeatedly to earn work credit.

The progress field, new stable paid role 11, actual resource/role receipts,
checkpoint envelopes, and independent prospecting, career-time and
lifetime readers are versioned. A controlled actual unified runner proves
one paid tick, checkpoint reinstall and two further paid ticks, matching
three paid role-11 actions and the actual hidden deposit reveal. It rejects
unlearned admission and forged result evidence. This is resource-access
wiring, not mining/extraction, completed operating level modifiers or
qualified career-rank reform. The remaining catalog pathways require their
own actual owners; do not add 156 fixed counters to every Pixel.
