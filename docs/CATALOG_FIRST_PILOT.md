# Catalog-first economy pilot (design only)

Build toward **1,000 distinct technologies and 1,000 linked careers**, not 1,000 bespoke mechanics. Expand the existing catalog, not a second source of truth. The current foundation has 156 technology/career design pairs and 140 resource categories; these counts are not executable coverage. D08 remains with its current owner. Do not change live simulation settings or launch the long runs for this pilot.

Use `lab/resource_catalog.tsv` for resources, `lab/technology_catalog.json` for technology IDs and prerequisites, `lab/economy_links.tsv` for career and resource links, and `lab/technology_balance_contract.json` for signed effects. Keep the existing D1000 world, D100 Pixel, D10 world follow-up rules. No new roll for a physical transfer. AI's 100 levels are separate; this pilot does not set its costs.

## Three worked rows

| Existing tech → career | Local demand | Physical inputs or access | Output | Effect under discussion |
| --- | --- | --- | --- | --- |
| Reliable farming → Farmer | Food reserve below target | Seeds, water, fertile soil, land and paid labor; existing prerequisite: domesticated crops | Food, with seed custody conserved | Use the shared +1% benefit and 0.5% counterweight per level. Proposed operational targets: usable food output and water cost. Existing contract says crop establishment/harvest; reconcile the target before wiring. |
| Basic shelter → Shelter builder (the early carpentry example) | Usable shelter capacity below local need | Wood, stone, durable tool access and paid labor; existing prerequisite: stone tools | Usable shelter capacity | Proposed construction example: +1% productivity and +0.5% tool wear cost per level. Existing shelter contract is about exposure and maintenance; don't silently replace it or add a duplicate Carpenter. |
| Timber processing → Sawmill worker | Timber reserve below local downstream orders | Harvested timber, tools and paid labor; existing prerequisites: forest management and metal workshops | Usable timber | Proposed targets: +1% usable yield and +0.5% wear cost per level. Derive yield from real harvested stock; do not create wood through a modifier. |

All three rows use the same conceptual shape: technology ID, career ID, prerequisite, service or stock need, inputs, usable output, bounded benefit, real counterweight. Attach the demand to the actual output or order: current Basic shelter uses **wood**, not processed **timber**; don't invent a demand link between the two. Use an existing timber consumer, such as Well builder, to exercise the processed-timber chain. Tools and labor can be occupied; land and soil are access/condition, not items deducted per action.

## Acceptance before scaling

1. **Catalog coverage:** Detect duplicate technology/career IDs, unknown resources, impossible prerequisite chains, and required manufactured inputs with no reachable producer. A named role counts as a design entry only. Track runtime coverage separately. Each ordinary technology has five levels; careers have five earned levels. Do not count advancement levels as new technologies.
2. **One shared work path:** On the real engine, start with a shortage and available inputs. Record the eligible worker, actual paid action, debits, credited output or service, and the resulting lower demand. Missing skill, capacity or inputs must prevent the same work. An existing retiree is still alive and must not be silently rehired.
3. **No per-career exception:** Use the same selector, work completion and evidence shape for the next row. Swap a fixture row's valid output/demand binding and show the common runtime follows the data rather than a special case keyed to a job name. Use the existing eligible tie-break rule; never force equal hiring frequency.
4. **Same modifiers and replay:** Verify levels 1–5 produce the intended benefit/counterweight (level 5 means +5% benefit and a 2.5% counterweight). Preserve uncertain outcomes at both ends; preserve resource accounting and demand on checkpoint/restart. Numeric base rates are inputs to later balancing, not invented in this contract.
5. **Scale in batches:** Draft resources first, then tech/prerequisite and career rows in dependency order. Validate each batch for duplicates and reachable producers across eras. Add catalog entries without changing the engine for each one; if a true new capability is necessary, implement one shared primitive and reuse it. Balance after wiring, using the integrated simulation.

This change does not implement an engine, qualify a role or close a blocker.
