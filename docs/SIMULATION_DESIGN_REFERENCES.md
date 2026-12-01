# Simulation design references — connected autonomous economy

Research reviewed 2026-11-30. These are conceptual references, not copied
assets, source code, recipes, balance constants or claims of scientific
accuracy. PocketGenesis's authoritative scope is MVP.md; the owner requires
autonomous Pixels, finite resources, entropy, chaos, adaptation and no
guaranteed outcome. The player does not assign jobs or steer the live world.

| Reference | Observed mechanic | PocketGenesis adaptation |
|---|---|---|
| [Civilization VI strategic resources](https://www.civilopedia.net/en-US/standard-rules/concepts/world_2/) and [Eureka moments](https://www.civilopedia.net/en-US/gathering-storm/concepts/science_3/) | Research reveals strategic resources; improvements enable their use; experience-linked research boosts. | Hidden finite deposits, locally retained knowledge, physical extraction, need/observation-guided experimentation. No science-point purchase or forced historical era. |
| [Dwarf Fortress labor](https://dwarffortresswiki.org/Labor) and [hauling](https://dwarffortresswiki.org/index.php/Hauling) | Work eligibility, workshops, raw materials, travel, stockpiles and worker priorities. | Shared survival-first job arbitration, individual skills, bounded inventories, real movement and labor. No player-issued job orders. |
| [Workers & Resources resource model](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Resources) and [distribution](https://wiki.hoodedhorse.com/Workers_Resources_Soviet_Republic/Distribution) | Production and transport depend on workers, suitable storage and equipment. | Staffed facilities, route capacity, correct stock types and full input/output chains. Idle factories have observable causes. |
| [Songs of Syx logistics](https://songsofsyx.wiki.gg/wiki/Logistics) | Warehousing, transport specialization and storage-dependent decay. | Real haulers, inventory provenance, spoilage and storage maintenance; benchmark bounded memory and avoid global stock teleports. |
| [Factorio mining](https://wiki.factorio.com/Mining) and [pollution](https://wiki.factorio.com/Pollution) | Resource fields, throughput, pollution and automation bottlenecks. | Shared material transformations, powered machines, local emissions and throughput limits. Do not copy free bonus ore or perpetual machines: preserve matter, wear and finite extraction. |
| [RimWorld work](https://rimworldwiki.com/wiki/Work) and [skills](https://rimworldwiki.com/wiki/Skills) | Work priorities, personal ability and skill learning/decay. | Aptitude, practice, apprenticeships, local demand, individual needs and autonomous reassignment. No skill class that overrides eligibility. |
| [Oxygen Not Included resource cycling](https://oxygennotincluded.wiki.gg/wiki/Resource_Cycling) and [temperature management](https://oxygennotincluded.wiki.gg/wiki/Guide/Temperature_Management) | Interacting energy, material and heat flows. | Explicit operating resources, cooling alternatives and waste/heat pathways; no resource-positive closed loops without actual environmental inputs. |
| [Eco](https://wiki.play.eco/en/Eco_Wiki) | Economic specialization and ecosystem damage interact. | Pollution, environmental carrying capacity, conservation and substitution arise from actual local activity. No scripted meteor deadline or guaranteed victory. |

## Implementation sequence and acceptance evidence
Reuse the existing survival work hook, movement, construction, tool wear,
knowledge and resource ledgers. Do not create independent simulators per
profession. The following is a dependency-ordered work queue under the
existing PX-20–24 and PX-40/41 gates, not a claim that these systems work.

1. One-site mining: finite deposits, paid labor, tool wear. Candidate exists;
   caller-provided training is not a runtime training system.
2. Hauling: a real worker picks up finite mine stock, travels under the
   ordinary movement/needs policy, and delivers to an eligible bounded
   inventory. Cargo must survive interruption or be accounted for after death.
3. Material transformations: inventory inputs, qualified facility, worker,
   time, tools, energy, outputs, residues, loss and maintenance. No input
   debit twice; full destination blocks the transaction.
4. Job eligibility and demand: shared arbitration, actual personal
   knowledge and skills, local shortages and labor availability; tradeoffs
   among subsistence, care, work and research. No worker performs two jobs
   for the same tick. Skills and professions are related but not equivalent.
5. Technology: actual research samples and operational inputs, discovery
   separate from deployment, improvement costs and counterweights. Different
   resources can motivate valid alternative paths.
6. Integration tests: absent miners stop production; full bins stop extraction;
   absent haulers prevent delivery; absent inputs stop smelting; worker death
   never duplicates or destroys unaccounted cargo; a trained replacement can
   resume work; a depleted mine stays depleted. Verify stock ledgers and
   deterministic replay, no hidden rescue and no forced collapse.

Track actual available/blocked jobs by reason, labor ticks, idle facilities,
material flow and losses, transport delays, unmet demand and skills. Observer
statistics remain read-only. Game abstractions are inspiration; historical
and physical calibration must use suitable real-world evidence. No activation
in persistent Elecrow worlds until schema, replay, capacity and hardware
gates pass.
