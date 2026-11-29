# Primitive-to-space capability coverage audit — 2026-11-28

## Verified existing coverage
The schema-1 catalog has 126 entries, all marked planned. The current integrated runtime has nine legacy discovery types, not 126 implemented capabilities. Traversing the actual AND graph gives 53 distinct ancestors of crewed_spaceflight and 42 ancestors of orbital_launch. The crewed path does not include farming, food_storage, granaries, refrigeration, germ_theory, flight, batteries, schools or libraries. Absence is not proof each particular technology must be mandatory; it demonstrates that physical services, alternative routes and operating evidence need explicit representation. The graph is a design skeleton, not a physically qualified space path.

## Candidate expansion and prerequisite corrections
These are design review candidates under PX-40/45/47/54, not new automatic unlocks or a fixed era schedule. Preserve existing IDs. Split entries when independently produced or lost capabilities change outcomes; otherwise represent improvements as parameters, recipes and quality levels. Review alternatives before changing the graph.

| Workstream | Missing or overly broad intermediate capabilities |
|---|---|
| Primitive subsistence | Plant-part identification, edible/toxic differentiation, harvesting/digging implements, stone shaping, fire ignition versus maintenance, fiber preparation, woven baskets, liquid containers, heat-safe vessels, safe water collection, food preparation, preservation, seasonal stores, child nutrition and knowledge transfer. |
| Cultivation and settlement | Germination, seed inventories, seasonal harvest, plant/animal selection, plows and traction, milling, fermentation, food storage losses, carpentry, bricks, mortar, surveying, pumps, water storage, sanitation and reliable transport. |
| Materials and mechanics | Actual ore composition and separation, furnaces, refractory linings, copper/tin supply or alternative qualified alloy route, casting, wrought metal, carbon control, heat treatment, glassmaking, metal fasteners, bearings, gears, pulleys, seals, measurement standards, replaceable tools. |
| Industrial and energy | Mechanical power transmission, boilers, pressure-safe vessels, pumps, machine tools and calibration, interchangeable parts, factory power and labor, chemical separation, fuel production, industrial materials, electrical conductors/insulation, motors, transformers, switching and grid stability, energy storage. |
| Science and healthcare | Reproducible measurement, mathematics beyond geometry, timekeeping, mechanics and gravitation, thermodynamics, electromagnetism, chemistry, microbiology, public health, clinical evidence, laboratory instruments, education and record preservation. |
| Electronics and computing | Electrical components, vacuum-tube or other viable early electronics, logical circuits, mechanical/electromechanical computation, silicon purification, crystal growth, wafer processing, patterning, deposition/etching, doping, metrology, packaging and testing, memory, processors, programming, communications and control systems. A modern integrated circuit is not a prerequisite for every early computation or mission. |
| Aviation and mission infrastructure | Aerodynamics, structural materials, navigation, instruments, control, ground testing, logistics, reliable parts, test facilities and actual qualified vehicles. Atmospheric flight is an optional engineering pathway rather than a universal rocket prerequisite. |
| Space mission services | Mathematical trajectory prediction (can predate electronic computers), mission-specific propulsion and structures, power and storage, avionics/control, thermal management, telemetry and ground tracking, verification, payloads, uncrewed flight, oxygen and water supply, waste handling, crew food and medicine, pressure integrity, crew training, reentry/recovery where required. Optional branches: docking, habitats, space suits, long-duration missions and probes. |

## Concrete graph review
- water_boiling lists only fire although its own evidence requires a heat-safe vessel. Add a physical vessel service with alternative eligible materials, not an unconditional pottery gate.
- bronze lists only smelting. Require real compatible metal feedstocks and verified alloy production; do not grant tin or copper from knowledge.
- factories lists precision_tools and collective_projects but not operating power, staffed machinery, input logistics or maintenance; qualify the actual services rather than one mandatory fuel.
- semiconductors collapses component and integrated-circuit manufacturing into one node. Separate basic components and precision chip fabrication; allow simpler computing pathways.
- orbital_mechanics currently requires computing. Mathematical celestial prediction and measurement can precede electronic computation; distinguish knowledge from guidance hardware.
- orbital_launch lacks explicit spacecraft power, structural integrity, thermal control, telemetry and ground services. Add mission-specific component evidence.
- crewed_spaceflight requires mission_reliability and life_support, but life_support currently omits explicit breathable atmosphere, crew nutrition, pressure integrity and mission-duration supply accounting. Require qualified services, not every agricultural/medical invention.

## Design rules
Use a local capability graph with AND/OR prerequisites and actual resource/service availability. Record personal knowledge, physical records, recipes, tools, skill, production, maintenance and deployment separately. A lost required supply or technique blocks reproducible downstream capability; viable alternative routes may substitute only after actual demonstration. Do not force historical sequence, dates, inventions or civilization success. Retain usable artifacts until actual wear/depletion; rebuild broken dependencies in order. Require adequate local labor and subsistence for the proposed industry or mission, not a single universal population number. A numeric technology-count target is not an acceptance test.

No official founding or space-ready claim until primitive subsistence, connected industrial paths and actual abstract mission services have been exercised with conservation, failure, loss/recovery and versioned persistence. Keep off-world simulation within existing original-planet observer boundary. Full spacecraft engineering is deliberately abstracted into validated simulation services, not literal hardware blueprints.

## Reference anchors
- ASML, How microchips are made: https://www.asml.com/en/technology/all-about-microchips/how-microchips-are-made
- NASA spacecraft onboard systems: https://science.nasa.gov/learn/basics-of-space-flight/chapter11-1/
- NASA spacecraft subsystems: https://www.nasa.gov/johnson/frontdoor/capabilities/spacecraft-subsystems/
- NASA life support: https://www.nasa.gov/reference/jsc-life-support-subsystems/
- NASA 2024 technology taxonomy: https://www.nasa.gov/otps/2024-nasa-technology-taxonomy/

These references support selected engineering distinctions, not exact game prerequisites or timing. Candidate expansion requires additional historical/material review. Current graph and runtime are unchanged by this audit.
