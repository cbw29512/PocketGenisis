# Elecrow Pixel status and fixed-world rendering contract

Owner-approved direction: 2026-12-03. This contract formalizes the Elecrow map and Pixel appearance. It is a view-only projection of authoritative simulation state, not a new simulation mechanic.

## 1. Fixed map geometry

- Elecrow remains an 800x480 display showing the complete 100x60 world grid at all times.
- One world tile maps to one 8x8 display block.
- No zoom, pinch zoom, camera pan or map scrolling on the Elecrow.
- Each living Pixel is represented by one actual screen pixel, not a multi-pixel person sprite.
- A deterministic transient layout assigns each Pixel a unique subpixel position inside its current 8x8 world-tile block. Stable ID ordering and collision resolution keep the same world state visually reproducible.
- A tile has 64 distinct screen-pixel positions. If more than 64 living Pixels occupy one world tile, the map can display at most 64 individuals there. It must not alter or cap the simulation population; tile inspection reports the actual resident count and visible count. This is a display-resolution saturation condition, not a gameplay population limit.
- Pixel marker positions are derived observer state only. They do not change canonical Citizen coordinates, movement, RNG, event history or checkpoints.

## 2. Status palette

Each living Pixel's one screen pixel uses the color for the highest-priority active condition. The exact color values are RGB565 constants in `observer_pixel_status.hpp`.

| Color | Display status | Source of truth |
|---|---|---|
| Green | Healthy | No higher-priority active condition |
| Orange | Hungry | Existing urgent-need threshold: hunger >= 12 |
| Blue | Dehydrated | Existing urgent-need threshold: thirst >= 12 |
| Yellow | Sick | At least one existing disease state has active illness |
| Purple | Exhausted | Existing fatigue sleep threshold (72) |
| Teal | Recovering | Health < 100, hunger <= 24, thirst <= 24, and no active illness; this matches existing health-recovery eligibility |
| Red | Critical | Hunger or thirst == 100 (the existing health-loss boundary), or health <= 20 (the existing founder-incapacitation boundary, used as a view-only warning for all Pixels) |

No new threshold changes the simulation. The critical health color is only a visual warning; it does not incapacitate mortal Pixels or alter their health.

### Primary-color priority

1. Critical.
2. Urgent need: if both hunger and thirst are >= 12, display whichever numeric need is higher; ties use the existing water-first rule. This does not change survival behavior.
3. Sick.
4. Exhausted.
5. Recovering.
6. Healthy.

A Pixel can have several simultaneous conditions. The primary color communicates the highest-priority one; touch inspection lists every active condition and displays the actual health, hunger, thirst, fatigue and illness state. A founder's identity never overrides the condition color; founder identity remains visible in the inspection record. Dead Pixels are removed from the living map and retained in the historical archive.

Do not show an "injured" color until an independent injury condition actually exists in the simulation. Health loss from hunger, thirst or disease must not be mislabeled as a separate injury mechanic.

## 3. Map composition

- Terrain remains the 8x8 tile background.
- People are single status-colored pixels, drawn over terrain and structures so their presence remains visible.
- Every implemented construction kind has its own tested 8x8 pixel-art silhouette and primary/accent palette: campfire, shelter/hut, food store, prepared field, irrigation channel and livestock enclosure. Additional hut and field slots reuse the correct matching archetype through `construction::kind_at`; they do not invent new types.
- Construction stage is visible: active work uses scaffold accents and an eight-pixel progress bar derived from actual `Site.work` and blueprint work; completed structures use their full type palette and completion bar; abandoned structures use a deterministic broken/ruin mask and retain their actual progress. No random draw or new world state is used.
- Tile inspection reports the actual blueprint name, stage, work/required work, and shelter condition/bed occupancy when those records are present. Missing condition state is labelled unavailable/not initialized, not treated as zero condition.
- Current one-tile construction records do not yet implement houses, workshops, mines, libraries, hospitals, factories, military bases, power plants, monuments, roads, bridges or railways. Do not draw any of these until the engine has authoritative records, location/footprint, lifecycle and (where applicable) transport connectivity. The requested future visual vocabulary remains an acceptance requirement, not a claim that those mechanics exist.
- Settlements emerge as connected clusters only when actual construction and infrastructure records support them. Village, town, city and metropolis labels/art must reflect real implemented settlement state, not population-only guesswork.
- Wildlife remains statistically simulated and is not drawn as individual wildlife dots on the default map.

## 4. Inspection and status visibility

- Touching a visible Pixel selects the nearest actual one-pixel marker; touch hit testing may use a larger hit radius for usability.
- The Pixel panel shows its primary color status and every simultaneous active condition, plus existing authoritative identity, age, health, hunger, thirst, fatigue, family, role and available attributes.
- Touching a tile reports actual living residents and the number of individual Pixel markers that fit in its 64 screen positions.
- Selection highlighting must not replace the Pixel's status color.
- The temporary tile-inspection panel displays the full status-color legend, and an individual Pixel panel shows its current status swatch and label. No permanent legend may obscure the full-world map.

## 5. Architecture and safety

- Status projection and pixel-slot assignment are pure, deterministic observer operations: no RNG, no writes to Citizen/World state, no new saved fields, no changes to tick order or rules identity.
- Use existing needs, disease, fatigue and health state. Do not create a parallel health/status system.
- Rebuild transient slots from stable IDs and current tile coordinates; do not persist display positions.
- The Elecrow remains the authoritative live world. The website is read-only and must use the same status semantics and actual source records; it may show richer details but may not invent state.
- Rendering and touch handling must not pause, accelerate or change simulation behavior.

## 6. Acceptance tests

1. Each modeled status resolves to its exact palette color; all palette colors are distinct in RGB565.
2. Need tie-breaking, critical priority, illness, fatigue and recovery priority match this contract.
3. Simultaneous condition flags are all visible in inspection even though only one primary color is drawn.
4. Status projection leaves every Citizen field and canonical world digest unchanged.
5. Pixel positions are unique within each tile up to 64 occupants, deterministic across redraw/restart for the same IDs and positions, and remain inside the authoritative tile.
6. More than 64 residents in one tile produces explicit visual overflow while preserving the exact living population and inspection count.
7. Touch inspection resolves the selected visible Pixel and reports all active conditions.
8. Observer-on/off replay produces identical simulation state, RNG and event history.
9. Physical Elecrow tests measure render latency, memory/PSRAM, frame stability, touch selection and dense settlement saturation. Host tests and a compile are not physical-device qualification.

**Status:** The first status projection, deterministic slot allocator, one-pixel renderer integration, touch inspection, temporary color legend and host regression test are implemented on the feature branch. A targeted PlatformIO smoke-build workflow now compiles the integrated Elecrow trial on relevant lab PRs; its result is pending. Physical screen/touch testing and the full building/settlement block renderer remain unqualified. Do not flash the device or change the official world as part of this work.
