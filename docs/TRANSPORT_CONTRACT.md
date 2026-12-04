# Land, water and transportation contract

Owner-approved direction: 2026-12-03. This contract extends PX-10, PX-13, PX-15 and the existing settlement/transport requirements. It is a design contract, not a claim that the mechanics are implemented. The current terrain, hydrology, fatigue and construction work is split across optional sidecars; none may be mistaken for complete canonical geography or production transport.

## 1. Authoritative data schema — proposed

Keep the fixed 100x60 world and existing stable Pixel/Citizen identities. Do not rename Citizen or silently change existing checkpoint bytes.

### Terrain and water geography

Each of the 6,000 terrain cells must expose an explicit physical surface classification:

- `land`
- `river`
- `lake`
- `ocean`

The terrain record also needs elevation, existing biome/moisture, and a stable connected `water_body_id` for water cells. Land uses the no-water-body sentinel. Coastline is derived from land cells adjacent to water; it is not a fifth biome. River flow/connectivity and lake/ocean boundaries must be validated. A water-resource stock is not a water surface: `Tile.water` remains freshwater inventory and must never decide whether a Pixel can stand or travel on a tile. The current `lowland` biome is not an ocean classification.

Ocean generation needs an explicit, seeded sea-level rule. River/lake classification must come from validated hydrology and surface topology, not from moisture alone. Persist or losslessly reconstruct the exact generated topology under a versioned terrain generator; do not regenerate it differently after restart.

### Pixel transit

Extend the logical Pixel state with:

- `travel_mode`: land, swimming, or aboard_boat
- `boat_id`: zero unless aboard a real boat
- a stable current destination/route intent when it cannot be safely reconstructed from authoritative decisions

Reuse the existing position, fatigue (0–100), rest intent, endurance and action state. Do not create a second stamina meter. If a Pixel is aboard a boat, the boat owns the moving position; passenger coordinates are derived from that boat and passengers do not independently step across the map.

### Roads, bridges, ports and boats

Represent transportation as actual persistent entities/links, not decorative map strokes:

- `RoadLink`: stable ID, connected land endpoints/path, road class/material, construction status, condition, capacity, construction tick and actual resource/labor ledger.
- `Bridge`: stable ID, water-body/channel reference, two land-bank endpoints, span, material, condition, capacity, construction status and resource/labor ledger. It joins land road links on both banks.
- `PortOrDock`: stable ID and land footprint, shore/water-body access, construction/operating condition and boat access.
- `Boat`: stable ID, design/class, current water tile or dock, connected water body, capacity, passenger references, cargo, hull condition, propulsion, construction tick and actual materials/maintenance/operating ledger.

A boat design declares which water classes it can safely navigate (river, lake, coastal water, open ocean), its capacity and its operating requirements. Technology unlocks designs and construction knowledge; it does not create a free boat or move a Pixel automatically. A boat must actually be built, serviceable, available and have capacity before boarding.

## 2. Movement and settlement rules

### Land

- Ordinary Pixel residency, homes, workplaces and settlements require a land tile.
- Ordinary land movement stays on connected traversable land and uses cardinal steps.
- Roads reduce actual travel cost only when the route follows a completed, connected road network.
- Roads are built on land. A road may cross a river only over a completed bridge or another explicitly implemented crossing.

### Swimming

- Swimming is a basic capability; no boat technology is required.
- A Pixel may enter river, lake or ocean water temporarily as a swimmer and move one real step at a time.
- Swimming adds fatigue per movement step, at a clearly higher rate than equivalent land travel. Endurance may reduce exertion through the existing capability system; do not invent a new attribute.
- Before entering water, movement planning must check that a reachable shore, safe landing or available rescue/boat is within a conservatively estimated fatigue budget. Do not send a Pixel on a swim it cannot reasonably finish.
- While swimming, urgent behavior prioritizes the nearest safe shore or available boat. A swimmer cannot perform ordinary land work or recover fatigue as if resting safely on land.
- If conditions change and a Pixel becomes exhausted in water, resolve rescue/exposure through explicit water-hazard mechanics. Drowning is a possible consequence of prolonged exhaustion/exposure, not an instant death merely for entering water. Its probability and timing require separate calibration and the normal mortality/event/history path.

### Boats

- A boat permits travel across connected navigable water beyond safe swimming distance.
- Boat travel is stepwise and consumes travel time; no teleportation or free inventory transfer.
- Passengers remain attached to the boat's position and count against its capacity. Boarding and disembarking require an accessible shore, port or dock and an actual free place.
- Propulsion affects costs: rowing/paddling requires crew effort and fatigue; sailing depends on appropriate equipment and weather; later powered vessels require their actual fuel/energy and maintenance. Passenger travel must not incur swimming fatigue.
- Hull condition, capacity, cargo, crew, weather, route access and required operating inputs constrain travel. Early craft need not be ocean-capable; later ship designs can unlock longer crossings.
- A vessel cannot jump between disconnected water bodies without a real portage, haul-out, canal or other constructed connection.

### Roads and bridges

- Roads follow traversable land and connect real destinations: homes, workplaces, resource sites, settlements, ports and public facilities.
- Road classes/materials improve through actual technology, construction labor and consumed materials; roads deteriorate and require maintenance.
- A bridge spans a suitable river/channel, anchors on land at both ends and joins a valid road path. It has structural condition and load/capacity limits.
- Do not draw roads across open water. Do not create bridges across oceans. Wide lakes and sea crossings use boats/ports unless a separately researched and constructed causeway is explicitly supported.
- Bridges, roads and ports are real infrastructure with construction, repair, damage and abandonment history. A map line alone is not evidence that a route is usable.

### Permanent settlement and water boundaries

- All permanent Pixel residence, homes, farms, workplaces, buildings and settlements must occupy land, including islands and coastlines.
- Swimming and being aboard a boat are temporary transit states only; neither creates a residential location.
- No homes, buildings, settlements, offshore platforms or underwater habitats may be constructed on river, lake or ocean tiles.
- No underwater civilization or Atlantis-style exception exists. Technology does not unlock underwater settlement.
- Ports and docks are land-based facilities that provide access to navigable water; boats remain vehicles, not floating settlements.

## 3. Deterministic state transitions

Use a stable cardinal-neighbor order and integer route costs. Route tie-breaking must be fixed; do not consume random draws merely to choose an equivalent path.

- land -> swimming: adjacent water, valid crossing plan and sufficient projected fatigue reserve
- land -> aboard_boat: reachable shore/dock, real available boat, capacity and compatible water body
- swimming -> land: reach an adjacent safe shore and clear transit state
- swimming -> aboard_boat: reachable boat with capacity; board as an explicit event
- aboard_boat -> land: boat reaches a valid shore/dock; disembark and clear boat reference
- aboard_boat -> aboard_boat: transfer only through a real supported boarding/transfer action
- any invalid surface, dangling boat ID, over-capacity boat, mismatched passenger position or disconnected route rejects the transition without partial mutation

Recompute routes from versioned geography and actual infrastructure when possible. If a route intent must survive a checkpoint, persist only the bounded destination/intent and deterministic route cursor needed for exact continuation; do not store an unbounded path per Pixel.

## 4. Shared mechanics and accounting

- Reuse the existing fatigue/rest and endurance mechanics. Add activity exertion to the shared fatigue primitive rather than a swim-only stamina resolver.
- Swimming fatigue must be measurably higher than land travel; rowing/paddling lower than swimming; sailing/passenger travel lower still, with actual weather/propulsion constraints.
- Reuse shared construction, material debit, maintenance, condition, event and mortality primitives. No free roads, bridges, boats, cargo or passengers.
- Keep Pixel attributes on the 0–100 scale and world probability resolution on the agreed d1000 scale. Physical route legality is deterministic; only explicitly modeled hazards use the shared probability engine.
- Record construction, departure, boarding, crossing, arrival, disembarking, damage, rescue and any drowning outcome with stable event IDs, Pixel/vehicle/infrastructure references, tick and location. Website and Elecrow render only these authoritative records.

## 5. Required validation and acceptance

1. Terrain tests prove land, river, lake, ocean and coast classification; same seed and rules produce the same topology and connected water-body IDs. `Tile.water` and lowland biome never masquerade as physical water.
2. Placement tests reject ordinary Pixel residence, buildings and settlements on water; accept islands/coastline; reject all permanent building or settlement placement on water; allow only land-based ports/docks adjacent to water.
3. Route tests reject land paths through water, reject ocean bridges, and accept a bridge only when both land banks and the road connections are valid.
4. Swimming tests show one-step movement, fatigue greater than equivalent land travel, safe-crossing admission, shore-seeking under fatigue, no safe-rest recovery while swimming and no partial/teleport movement.
5. Boat tests require discovered design plus actual built boat, test class/water compatibility, connected water-body routes, capacity, boarding/disembarking, cargo conservation, condition, propulsion cost and restart while passengers are aboard.
6. Rescue/exhaustion tests cover a swimmer whose safe route changes; drowning risk uses a calibrated hazard and normal event/mortality accounting, never a threshold-only instant death.
7. Same-seed uninterrupted and checkpoint/resume runs match Pixel positions, fatigue, boat occupancy, route events, infrastructure state, resource ledgers and world digest.
8. Multi-seed NucBox runs report swimming/boat crossings, travel time, fatigue, rescues, drowning exposure, road/bridge use, construction/maintenance costs and invalid-placement counts. Physical Elecrow timing/memory and touch rendering remain separate release gates.

## 6. Implementation order and current status

1. Finish authoritative terrain topology: explicit sea level/ocean, rivers, lakes, connected water bodies and durable terrain identity.
2. Add land/water placement validation before enabling any water movement.
3. Land pathfinding is implemented with bounded deterministic search; add roads and bridges as real links to the shared route graph.
4. Extend the existing fatigue primitive with activity-based exertion; qualify safe swimming and shore-seeking.
5. Add boat construction, capacity, boarding, water-body navigation and propulsion.
6. Add land-based ports/docks; permanent offshore and underwater habitation are out of scope and prohibited.
7. Add renderer/website projections after authoritative state and event history are durable.

**Current status:** authoritative terrain topology is integrated into candidate world admission and the full-engine state. A domain-separated, seed-derived sea level (provisional range 96–112) defines border-connected ocean; hydrology defines rivers and lakes; connected water-body IDs and coast classifications are deterministic. The 32-seed host audit observed ocean tiles 43–2,759 (mean 1,451), river tiles 99–1,085 (mean 456), lake tiles 1–32 (mean 12), total water tiles 1,040–2,859 (mean 1,919), and 3–16 connected water bodies (mean 9). These are observed sample ranges, not forced targets; the test rejects all-land/all-water maps and missing river/lake topology. Surface class, sea level, rule identity and water-body IDs are stored on authoritative World tiles and serialized by the versioned lab_biology and shared checkpoint codecs. Full integrated-state validation checks topology and seed identity; founders, living Pixels and building sites must remain on land. Resource search and construction start/resume reject water tiles. Ordinary land movement now uses bounded deterministic pathfinding to route around rivers and lakes without entering water; its runtime workspace is World-owned, bounded and excluded from checkpoint bytes. The Elecrow renderer and website still need to consume these persisted fields. Swimming, boats, fatigue costs, ports, roads and bridges remain separate implementation gates. Permanent offshore or underwater habitation remains prohibited. Do not claim water transport until the corresponding movement, persistence/replay and device-rendering gates pass.
