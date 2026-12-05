# Contextual adult reproductive motivation

Owner direction, 2026-12-05: like a needs-based life simulation, strong innate motivation competes with other needs. A healthy adult in a lush safe oasis should have much higher motivation than a sick older adult in dangerous water-scarce land. No forced population compensation.

## State and logic

Reuse Citizen.reproductive_drive (0–100), existing hunger, thirst, health, fatigue, life stage, age, utility_ai care/survival and actual reachability. The pure candidate in core/reproductive_context.hpp receives normalized food security, freshwater security, safety and care pressure as transient inputs. Do not add persistent duplicates. High unmet needs are adverse; high security is favorable. Strongest survival constraint limits opportunity. Immediate danger suppresses the target; adult age motivation and care burden modify it. Drive approaches the target with bounded 8-point rise and 16-point fall per existing biological pulse; these are experimental parameters. Unknown input produces an invalid assessment rather than fabricated security.

The candidate uses a distinct behavioral age curve from the existing biological fertility curve. Qualify their combined effect rather than assume independent biological evidence. Proposed conception curve is 0–950 winning d1000 faces at peak biological fertility, using the limiting partner's drive; it is not the previous 7–63% experiment, nor a permanent setting. Retain actual age fertility, partner eligibility, gestation, resource constraints and one initiated draw per adult/year. Founders use existing sanctuary policy. No underage reproduction or new random draw.

## Integration and evidence

Safety must be derived from actual accessible local wildlife/exposure, settlement defenses, other qualified hazards and observed conditions, not a biome label or global population. Food and freshwater security must come from reachable usable supply and actual demand, not stock alone; saltwater never counts as drinking supply. Reuse utility context and local care responsibilities. A desert with reliable wells and shelter can become a secure place. Abundant food cannot compensate for critical thirst. Immediate threat must also block actual partner seeking/attempt admission, not merely lower a slowly changing meter. Unknown safety is not an automatic grant or penalty; do not activate the candidate without qualified inputs.

Record actual context, old/new drive, limiting pressure, age multiplier, eligibility, applied odds and roll only where evaluated; distinguish a rejected opportunity from an actual die. Compare same-revision matched seeds and controlled oasis/desert, young/older, healthy/ill and care scenarios. Check reversible recovery, no population targets, no rerolls, deterministic checkpoint replay and device cost. Existing default and higher-fertility experiments remain unchanged. This PR is a pure tested-by-fixture candidate; CI and runtime integration pending.
