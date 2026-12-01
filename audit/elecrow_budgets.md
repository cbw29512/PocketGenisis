# Elecrow 7" (ESP32-S3-WROOM-1-N4R8) resource budgets

Board: ESP32-S3, dual-core LX7 at 240 MHz, 512 KB SRAM, **4 MB flash**, **8 MB octal PSRAM**, 800×480 RGB565 panel, GT911 touch, micro-SD over SPI ([Elecrow product page](https://www.elecrow.com/esp32-display-7-inch-hmi-display-rgb-tft-lcd-touch-screen-support-lvgl.html); `benchmarks/elecrow/platformio.ini`: `flash_size=4MB`, `maximum_size=3145728`, `memory_type=qio_opi`).

Legend: **M-dev** = measured on the physical device by the owner (`benchmarks/elecrow/INTEGRATED_SD_EVIDENCE.md`); **M-host** = measured on host in this review (`evidence/`); **C** = computed; **E** = estimate, which must be measured on the device before release.

## 1. Memory
| Item | Value | Source |
|---|---|---|
| Static internal RAM (graphical observer firmware b61ae7b) | 50,116 / 327,680 B | M-dev |
| Internal heap free during run | 271,696–311,048 B | M-dev |
| Loop task stack high-water free | 57,820–62,588 B | M-dev |
| PSRAM free: sim only / with observer | 8,038,027 / 7,269,827 B | M-dev |
| `integrated::State`, default (device) profile | 320,896 B | M-host `sizes_default_profile.txt` |
| … of which wildlife 102,000; archive 49,152; tiles 48,000; drainage 36,000; minerals 24,000; descendants 20,320; fish 18,088; terrain 18,000 | | M-host |
| State, civilization-beta | 329,824 B | M-host |
| State, 4,096 trial | 2,269,120 B (descendants 524,288; archive 1,179,648; wild 366,016) | M-host |
| Checkpoint image (default; seed 1, 255 living) | 268,848 B | M-host |
| Checkpoint image (4,096; 512 living) | 409,299 B | M-host |
| Framebuffer 800×480×2 (×2 if double-buffered) | 768,000 (1,536,000) B | C |

**v2 projection at 4,096 resident Pixels** (C). Pixel ~160 B × 4,096 = 655 KB. Ecology/terrain ~350 KB. Resident history window (last 1,024 records) ~150 KB; full history on SD. Encode buffer ≤ 1.2 MB, or 64 KB if the save streams section by section. Total ≲ 2.4 MB PSRAM with streaming encode, against ~7.2 MB available, leaving ≥ 4.5 MB headroom. **Acceptance:** PSRAM free ≥ 2 MB and internal free ≥ 96 KB at peak in a 72 h soak at capacity.

## 2. Flash (4 MB; app partition 3 MB, huge_app.csv)
Firmware is 730,533 / 3,145,728 B (23%, M-dev). v2 adds a rules table and codec, estimated at +150 KB (E). Flash is **not** used for world data. NVS and SPIFFS stay unused for saves, so there is no flash wear from the simulation. Budget: firmware ≤ 2.0 MB, which leaves room for OTA if the partition table is later split (2 × 1.5 MB). Flash wear leveling applies only to SPI-flash FAT ([ESP-IDF FATFS docs](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/storage/fatfs.html)); SD wear is handled by the card's controller.

## 3. Time per tick and ticks per real day
- Device pacing rates are 1, 3, 12, 24 and 48 ticks/s, with 12 as the default ("nominal 1 h per sim-year") (`observer_settings.hpp:6`). The loop runs at most 4 steps per iteration (`integrated_sd.cpp:282`).

| Speed (ticks/s) | Ticks per real day | Sim-years per real day | Real minutes per sim-year | Budget per tick (100% CPU) |
|---|---|---|---|---|
| 1 | 86,400 | 2 | 720 | 1,000 ms |
| 3 | 259,200 | 6 | 240 | 333 ms |
| **12** | **1,036,800** | **24** | **60** | **83 ms** |
| 24 | 2,073,600 | 48 | 30 | 41.7 ms |
| 48 | 4,147,200 | 96 | 15 | 20.8 ms |

- Host cost (M-host) is p50 3.5–23 µs, p99 ≤ 142 µs and max 457 µs at 0–256 living (default). For 4,096, p50 is 69.5 µs at ~500 living, with a max of 3.17 ms.
- Device cost (**E**, 30–80× host) is ~0.1–1.8 ms p50 at 256 living, and ~2–6 ms p50 at 500 living for the 4,096 build. A rough extrapolation to 4,096 living is ~15–50 ms. **The 48 t/s setting may not be sustainable at 4,096 living.** The engine must degrade gracefully by reducing the achieved rate (observable in Settings) and never by skipping phases or changing rules.
- **Acceptance (device):** p99 tick ≤ 25% of the per-tick budget at the selected speed, and the achieved rate is ≥ 95% of the target at 12 t/s with 4,096 living. Measured with the existing `observer_diagnostics` (actual ticks/s, busy %, peak step).

## 4. SD storage, save cost and wear
- The SD bus is SPI at **4 MHz** (`integrated_sd.cpp:259`). A full save of ~263 KB takes **3.32–3.38 s** (M-dev), which is ~80 KB/s, or ~16% of the raw 4 Mbit/s.
- The autosave interval is 60,000 ms of real time (`storage/autosave_clock.hpp:11`), and the save is blocking. It **stalls the simulation and UI 3.3 s per 60 s (5.5%)**, and at 4,096 scale it would be ~5–7 s (E).
- Write volume (C, independent of speed because the save is wall-clock driven): 268,848 B × 1,440 saves = **387 MB/day ≈ 141 GB/year**.
- SD wear (E): a 64 GB consumer microSD with a conservative ~300–1,000 full-card program/erase cycles of endurance gives roughly 19–64 TB written, which is 135–450 years at 141 GB/yr. Wear-out is not the limiting factor; **FAT metadata updates and power-loss behaviour are**. The alternating-slot scheme (`storage/fat_identified_slots.hpp`, O_TRUNC write to the inactive slot, readback verify) protects the other slot. Recommend a high-endurance or industrial card for multi-year runs.
- Growth per sim-year (C, after S4/S2 move history to SD):

| Population regime | Deaths/yr | History (96–144 B/record) | Event log (est. 32 B × events) | Total per sim-year |
|---|---|---|---|---|
| Current device worlds (~10–255 living) | 2–30 | ≤ 4 KB | ≤ 0.5 MB | ≤ 0.5 MB |
| 4,096 living, forager hazard (~3%/yr) | ~120–400 | ≤ 60 KB | 2–6 MB | ≤ 6 MB |

  Over a 1,000-sim-year world (~42 real days at 12 t/s) the total is ≤ 6 GB, which fits a 32–64 GB card. **Acceptance:** history is append-only and segmented; the card-full condition must pause saving visibly, never overwrite history, and keep the last good slot.
- Checkpoint growth: the snapshot size is bounded (fixed capacity plus resident history window). It does not grow with sim-years.

## 5. Recommended device changes (plan step S8)
1. Raise the SPI clock to 20 MHz, then 40 MHz, as an owner-run experiment with readback verification. The expected full save is ~0.5–1 s (E).
2. **Incremental saves:** write only dirty sections (terrain is immutable; tiles change every tick but the rest is sparse), with a full snapshot every N saves.
3. **Non-blocking saves:** encode into a PSRAM double buffer at a tick boundary, then write it from a task on core 0 while the simulation continues on core 1. The snapshot remains consistent because it is taken at the tick boundary.
4. Make the autosave interval a function of simulated time with a wall-clock floor (e.g. every max(60 s, 1 sim-day)) to reduce volume at low speeds. This is an owner decision because it changes the data-loss window.
5. Power-cut qualification: 200 randomized power interruptions during writes. Restore must select the newest valid slot every time (checklist D-4).

## 6. Multi-year longevity
| Risk | Bound or mitigation |
|---|---|
| `tick` u64 overflow | 2^64 ticks / 48 t/s ≈ 1.2×10^10 years; none |
| `generation` u64 | none |
| Timer wrap | **Verified safe:** `now_ms()` uses the 64-bit `esp_timer_get_time()/1000` (`integrated_sd.cpp:75`), and `autosave_clock` faults rather than misbehaving if time goes backwards (`autosave_clock.hpp:18`). No 49.7-day `millis()` wrap. Keep it this way (checklist D-6) |
| Citizen id exhaustion | v1 slot ids reuse is impossible (P0-2); v2 u64 monotone means none |
| History archive in RAM full | v1 halts births (P0-2 and the D2 run's capacity_stop at 224 y); v2 retires history to SD |
| SD full | visible pause, keep the last slot (above) |
| Heap fragmentation | no per-tick allocation in core (verify by heap min over the 72 h soak) |
| Brown-out / power loss | dual slots plus readback; qualification D-4 |
| No RTC | the simulation needs none; `created_utc` is metadata and optional |
