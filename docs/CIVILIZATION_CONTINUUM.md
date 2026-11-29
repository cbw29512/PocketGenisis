# Civilization continuum — owner-directed development roadmap
Status: design workstream, not a claim of implemented eras or release readiness.
Extends the existing MVP, G2–G6, G8a, G9 and PX-40/41; no change to official-world launch approval.

## Objective and boundaries
Two immortal founders and mortal descendants build a civilization from subsistence through possible space exploration and speculative futures. No fixed Earth chronology, era-triggered bonuses, victory condition, guaranteed inventions or forced societal structures. Historical development was diverse and nonlinear; surviving or advancing is not guaranteed for mortal populations. The original terrestrial map remains fixed. Offworld regions are a proposed separate versioned extension, not a resizing of the founding map.

Historical references: Smithsonian Human Origins (https://humanorigins.si.edu/education/introduction-human-evolution), Smithsonian innovation and adaptation (https://humanorigins.si.edu/research/east-african-research-projects/evolution-human-innovation), Our World in Data long-run technology (https://ourworldindata.org/technology-long-run), NASA local-resource utilization (https://www.nasa.gov/overview-in-situ-resource-utilization/). Use historical evidence to calibrate ranges and dependencies, not impose Earth dates or demographics. Science-fiction references are creative inspiration only; no copied content, lore, faction names or assumed physical validity.

## Universal domains (develop together)
- Biology: heredity, maturation, reproductive health, nutrition, aging, disability and recovery.
- Ecology: species populations, habitats, predation, climate, water/soil cycles, agriculture, finite deposits, pollution and biodiversity.
- Health: illness, local spread, sanitation, injury, environmental exposure, caregiving, medical knowledge and changing mortality.
- Psychology: needs, personality, relationships, learning, risk assessment, fatigue, cooperation and conflict.
- Economy: labor, tools, extraction, production, reserves, transportation, trade, scarcity, specialization, exchange and maintenance.
- Society: families, households, communities, institutions, governance, law, diplomacy, inequality, education and collective decisions.
- Culture: language, naming, art, music, ritual, beliefs, stories, records, local knowledge and historically meaningful projects.
- Engineering: materials, mechanisms, power, infrastructure, transport, computation, automation, habitats and exploration.
- History: actual causal events, individual identity, regional and global statistics, inventions, losses, recovery and archival provenance.

## Branching capability roadmap (labels for observers only)
| Capability cluster | Examples of earned capabilities | Constraints to model |
|---|---|---|
| Subsistence | gathering, fire, stone tools, shelter, caregiving, tracking | local resources, weather, predators, injury |
| Settled food systems | pottery, storage, domestication, irrigation, sanitation | water access, soil, spoilage, disease, labor |
| Villages and cities | crafts, writing, records, roads, wells, metallurgy | construction, maintenance, trade, institutions |
| Complex societies | regional trade, governance, medicine, mathematics, education, diplomacy | surplus, resource access, knowledge transfer, conflict |
| Mechanization | mills, precision tools, steam, industrial chemistry, mass production | fuel, materials, pollution, occupational risk |
| Electrical and scientific | grids, engines, communication, public health, laboratories | generation, distribution, training, waste |
| Information age | electronics, computers, networks, automation, modern medicine | semiconductor supply chains, energy, skills, resilience |
| Near future | advanced robotics, clean energy, closed-loop recycling, additive manufacturing | feedstock, power, maintenance, heat rejection |
| Spaceflight | rocketry, satellites, orbital habitats, life support, local resource extraction | launch energy, mass, radiation, reliability, logistics |
| Interplanetary | autonomous infrastructure, offworld settlements, long-duration travel | communications delay, closed-loop resources, local autonomy |
| Speculative future | advanced fabrication, fusion-supported economies, exotic propulsion hypotheses, autonomous machine societies | explicit fictional assumptions; energy/material accounting; distinct versioned capability gate |

Clusters overlap; cultures can skip, combine, lose or rediscover capabilities where prerequisites permit. Progress requires locally available knowledge, workers, skills, tools, time, resources, infrastructure, and experiments with meaningful failure. Deployment and maintenance—not discovery alone—produce effects.

## Science-fiction reference register (concepts, not copied game content)
- Star Trek: exploration, medical diagnostics, advanced fabrication, cooperation and post-scarcity questions; scarcity persists unless actual production capacity removes it.
- StarCraft: divergent societies, specialization, technological/ecological adaptation, competing resource strategies and asymmetric institutions.
- Star Wars / Return of the Jedi: interplanetary trade, robotics, large infrastructure, political systems and remote settlements.
- Dune: severe environmental scarcity, resource dependence, water conservation, ecology and political power.
- Additional candidates: The Expanse (orbital logistics and habitat constraints), WALL-E (automation and environmental degradation), Interstellar (long-duration exploration and habitat survival).
Scientific baseline and speculative content must be distinct. Faster-than-light travel, fictional fields and matter replication are not established engineering. No canon reproduction, named franchise technology, or guaranteed discovery. Use original names and independently designed rules.

## Logical schemas (design only, version before coding)
Capability: stable ID, evidence class (historical/established engineering/emerging/speculative), prerequisites, alternatives, local knowledge, skill, material and energy inputs, required tools/site, effort, failure modes, output primitives, maintenance, rule version.
Society: stable entity ID, membership, locality, institutions, shared resources, relationships, knowledge access, governance history; no mandatory single global society.
Hazard: stable source ID, exposure, locality, affected IDs, severity, mitigation, outcome and causal event links; shared health effects rather than separate death engines.
Offworld region proposal: stable region ID, parent world identity, boundary, environment, resources, travel/communication connections and local clock contract. Preserve terrestrial coordinates and existing histories. Separate release review before activation.

## Current implementation order
1. Measure present mortality, care, disease, resources and demographic rates; retain baseline experiment.
2. Shared injury/recovery provenance, wildlife encounters, environmental illness and sanitation; qualify controlled fixtures.
3. Local work and knowledge, logistics, renewable and finite stocks, settlement institutions and durable history.
4. Validate executable technology paths using shared resource/work/knowledge primitives; include loss and alternative paths, not scripted unlocks.
5. Extend energy, manufacturing, communication and space systems only with reviewed schemas and measured hardware budgets.
6. Speculative futures need separate assumption review and executable evidence; never block existing safe test worlds.

## Definition of Done for each increment
Schema, units, rules and prerequisites documented before code. Conservation, locality, stable identity, founder invariants, deterministic replay, failure paths, history integrity, same-seed comparison, performance and memory evidence. Keep observer separate, publish unfavorable results. Use NucBox for bounded experiments and Elecrow for qualified supported populations; do not equate host throughput with hardware feasibility. Multi-seed distributions, not a fixed outcome from Seed 43. No production migration or official founding without existing gates and explicit authorization.
