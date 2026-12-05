# Fictional disease evolution and continuity contract

Owner-approved direction, 2026-12-05. Extends MVP PX-09, PX-27/28, PX-32 and PX-40. Design only; no runtime admission, final probability calibration, release certification or changes to the frozen 10,000-year control.

## Objective

The world begins resource-rich, not risk-free. Fictional disease populations, Pixel susceptibility, environment, mobility, settlement and medical capabilities interact over time. Neither permanent safety nor inevitable epidemics are required. Preserve a world that can thrive, stagnate, regress or collapse under identical rules and independent seeds. Keep the current 45-year experimental biological median unchanged until competing mortality and healthy lifespan are measured separately.

## Data and state

- Bounded active fictional strain registry: immutable strain ID, display name, abstract illness category, parent lineage reference if applicable, catalog profile ID, origin tick, lifecycle status. Use fictional game profiles; no genomes, molecular mechanisms or real pathogen engineering.
- Reuse existing per-Pixel illness, recovery, immunity and inherited susceptibility state where compatible. Distinguish immunity acquired during life from inherited traits. Persist only necessary state.
- Exposure records reference actual local conditions, contact or other qualified game mechanics. Planned categories include contact, food/water, animal-associated and wound-related illness. Noninfectious occupational illness is classified separately.
- History records immutable origin, observed cases, recovery, deaths, outbreak extent, disappearance and applicable intervention evidence. Distinguish unavailable measurements from zero. First recorded case is not proof of biological origin.
- Bound active slots independently of historical records. Durable archives preserve extinct or inactive identities. Capacity limits must be explicit; never silently delete active illness or history.

## Logic and boundaries

1. Reuse authoritative exposure, health, immunity, care and mortality paths. Require actual exposure conditions; avoid invented cases or forced deaths.
2. Resolve eligible individual game outcomes under the d100 convention; reserve d1000 for eligible world-event proposals. Existing higher-precision legacy draws remain versioned until separately reconciled.
3. Represent fictional disease change through a bounded, curated catalog of abstract game profiles. Changes can be neutral, mild, adverse or disappear; no optimization for transmissibility, lethality or evasion of protection, no automatic escalation with civilization age, and no biological mutation model.
4. Actual local sanitation, safe food/water, housing and medical services may reduce relevant hazards or improve care; require available capability, labor and resources. No universal immunity or free treatment. Crowding and connectivity may affect actual exposure, not create cases from nothing.
5. Preserve Eden protection and founder immortality under the existing sanctuary contract. Prevent duplicate damage, deaths and archive entries.
6. Observer history is read-only. Use bounded local contact checks and scheduled work rather than map-wide all-pairs scans. Stable ordering, seeded decisions and versioned checkpoint identity are mandatory.

## Qualification / definition of done

- First reconcile the current two-strain engine and audit existing exposure denominators, observed cases, recoveries and deaths. The frozen control showed seven disease deaths over 4,651 combined simulated years; sparse outcomes alone do not prove the dice are faulty.
- Qualify shared injury/mortality attribution and each new exposure pathway before enabling additional fictional profiles.
- Demonstrate no exposure without eligible conditions, ordinary recovery, correct sanctuary exclusions, meaningful local prevention, recorded disappearance, bounded registry behavior and preserved historical identities.
- Compare matched seeds with and without qualified capabilities. Report age-specific outcomes, exposure denominators, uncertainty, disease-related labor loss, founder dependency, resource costs and natural zero-outbreak histories. No population or casualty targets.
- Checkpoint/restart must reproduce active registry, individual state, event history and RNG behavior; fail closed on unknown schema, corrupt state or invalid references. Verify archive integrity, observer noninterference, memory and tick cost on the target hardware before activation.
- Do not claim a technology, pathway or disease is operational solely from its catalog entry. Final numeric calibration and actual runtime qualification are outstanding.
