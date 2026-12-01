NI,P,IU,V,BL="Not implemented","Partial","Implemented unverified","Verified","Blocked"
H="docs/FULL_PROJECT_HANDOFF.md"
# ---------------- Owner constraints (FULL_PROJECT_HANDOFF.md section 2/3) ----------------
row("OWN-01","Owner constraint",(H,r"autonomous, offline-first civilization simulator"),"integrated::Simulation (core/integrated_world.hpp:139-256); no input path mutates state (observer read-only)",["integrated_world.hpp"],"State, Observation","n/a",IU,"R/C","Autonomy holds (no player input in tick). Exit: OBS on/off and touch-on/off canonical-state equality test on device.","S0,S8")
row("OWN-02","Owner constraint",(H,r"Exactly two original immortal Founders"),"world.hpp:274-306 initialize(); mortality.hpp:15-21 immortal floor health>=1; life_stage() founders always adult (world.hpp:160)",["world.hpp","mortality.hpp"],"World.founders[2]","n/a",IU,"R","Founder immortality verified in all runs. Exit: keep invariant across rules v2; founders injured/incapacitated must recover (founder_recovery).","S5")
row("OWN-03","Owner constraint",(H,r"retain personal knowledge, can teach others"),"discovery.hpp:63 known[2]; teach() founder<->founder only (discovery.hpp:89-101)",["discovery.hpp"],"discovery::State.known[2]","Partial",P,"R","Founders teach each other only; cannot teach mortals (harness p0_04). Exit: per-Pixel knowledge; founder->Pixel teaching transaction.","S6","P0-4")
row("OWN-04","Owner constraint",(H,r"Mortals can die, societies can fail"),"mortality.hpp:45-82; no rescue/refill rules found",["mortality.hpp"],"World.archive","n/a",IU,"R","Collapse observed in sims (no guaranteed survival). Keep: no added floors/rescue in v2.","S5")
row("OWN-05","Owner constraint",(H,r"Same rules and same seed must replay identically"),"SplitMix64 streams (rng.hpp:7-29, world.hpp:16); integer rules; -fwrapv -ffp-contract=off",["rng.hpp","world.hpp"],"World.streams[10], seed, tick","Verified (host)",IU,"R","Host: byte-identical across runs, -O0/-O2, 4,322 save/reload cycles. Missing: host<->ESP32 equality (float terrain generation terrain_probe.hpp:27-41).","S0,S8")
row("OWN-06","Owner constraint",(H,r"different seeds must lead to genuine different"),"world_admission.hpp; device create(42)/create(43)",["world_admission.hpp"],"founding.accepted_seed","Partial",BL,"R","Blocked on device by fixed seeds (P0-3); 32-seed outcomes bimodal & constant-driven (births ceiling P0-1).","S1,S5","P0-3,P0-1")
row("OWN-07","Owner constraint",(H,r"No victory screen, guaranteed survival"),"No quota/victory code found (grep). Caps that act as quotas: lifecycle.hpp:36-97 (births), world.hpp:134-139 (lifetime)",["lifecycle.hpp"],"n/a","n/a",P,"R/C","Engine contains de-facto global birth ceiling and lifetime cap = 'permanent gameplay birth ceiling' forbidden by MVP.md:76.","S4,S5","P0-1,P0-2")
row("OWN-08","Owner constraint",(H,r"Fixed 100 x 60 terrain"),"world.hpp:13 width=100,height=60; Tile[6000]",["world.hpp"],"World.tiles","n/a",IU,"R","Holds. Keep as schema constant WORLD_W/H in v2 manifest.","S2")
row("OWN-09","Owner constraint",(H,r"43,200 ticks/year"),"world.hpp:14 ticks_per_year=43200; discovery cadence 60 vs 43200 (discovery.hpp:55)",["world.hpp","discovery.hpp"],"tick, knowledge.cadence","Partial",P,"R","Acceleration must change speed only; cadence param changes research rate 720x (D8). Exit: identical state at equal ticks for 1x and 72x.","S6")
row("OWN-10","Owner constraint",(H,r"NucBox is a separate accelerated test laboratory"),"lab/, tools/lab_world.cpp, lab/run_species_audit.py",[],"n/a","n/a",IU,"R","Lab never authors device world (no import path from lab to device). Keep.","S0")
row("OWN-11","Owner constraint",(H,r"Long-lived world continuity"),"storage/integrated_checkpoint.hpp; A/B slots; no migration (integrated_checkpoint.hpp:121-123 supported_rules)",["integrated_checkpoint.hpp"],"PGCI layout v1..8 / rules 1..15","Partial",P,"R","No migration function; layout chosen by macros; history capped. Exit: v1->v2 migration tested on every committed fixture + owner test world.","S2,S4")
row("OWN-12","Owner constraint",(H,r"Preserve the owner's current test world"),"rules dispatch supported_rules() integrated_checkpoint.hpp:121",["integrated_checkpoint.hpp"],"rules version","n/a",P,"C","Owner test world format/rules unknown to reviewer. Exit: inventory owner world header (magic/version/rules) before any rules change; legacy rules path kept executable.","S0,S2")
row("OWN-13","Owner constraint",(H,r"No autonomous flash/reset"),"maintenance/host_reset.hpp (host only)",[],"n/a","n/a",IU,"C","No auto-reset code on device. Keep: reset only via authenticated maintenance transaction.","S8")
row("OWN-14","Owner constraint",(H,r"no fixed maximum age for mortals"),"lifecycle.hpp:137-139 lifespan 60+U[0,20]; mortality.hpp:44; population.hpp:159 validator 60..80",["lifecycle.hpp","mortality.hpp","population.hpp"],"Citizen.lifespan_years","Partial",NI,"R","Violated in D/B profiles (harness p0_05). senescence.hpp/natural_balance_mortality.hpp exist only in lab/trial. Exit: hazard mortality, survival >100 representable.","S5","P0-5")
row("OWN-15","Owner constraint",("docs/MVP.md",r"permanent gameplay birth ceiling"),"lifecycle.hpp:35-97",["lifecycle.hpp","reproductive_drive.hpp"],"pregnancies[]","n/a",NI,"R","Violated: <=72 opportunities/yr world-wide, one pair each (harness p0_01).","S5","P0-1")
row("OWN-16","Owner constraint",("docs/MVP.md",r"Balance means consistent causal ecological rules"),"wildlife.hpp breeding 152-153; no refill rules",["wildlife.hpp"],"wildlife::Wildlife","n/a",P,"R","No artificial refill (good). Breeding not food-limited => irruption/crash (D9). Fix by causality, not targets.","S7")
row("OWN-17","Owner constraint",(H,r"Hardware / security / launch"),"benchmarks/elecrow/*; no soak/power-cut evidence",[],"n/a","n/a",NI,"D","72 h soak, power-cut, write-endurance not evidenced.","S8,S9")
row("OWN-18","Owner constraint",(H,r"Knowledge and technology"),"discovery.hpp (9-10 techs); lab/technology_catalog.json 147 nodes runtime_enabled 0",["discovery.hpp"],"knowledge","Partial",P,"R","Founder-only; catalog not executable.","S6","P0-4")
# ---------------- Acceptance gates ----------------
G=[("G1",r"^1\. New world explicitly initialized","integrated_world.hpp:154-175 create/restore; storage/checkpoint.hpp; identity_manifest.hpp; integrated_sd.cpp:171-185",["integrated_world.hpp","integrated_checkpoint.hpp","identity_manifest.hpp"],"seed, streams, World, history","Partial",P,"R","Host restore verified (4,322 cycles); device fixed seed; no fresh-device seed persistence test.","S1,S4","P0-3"),
("G2",r"^2\. Seeded host tests","161 tests (tests/*.cpp)",["survival.hpp","discovery.hpp","founder_recovery.hpp"],"n/a","Partial",P,"R","Knowledge loss impossible (founders only hold knowledge); roles = personality argmax.","S6","P0-4"),
("G3",r"^3\. Seasonal weather","terrain_renewal.hpp:39-99; regional_weather.hpp; deprivation via survival.hpp",["terrain_renewal.hpp","regional_weather.hpp"],"tiles, weather cache","Partial",P,"R/C","No cold/heat exposure cause; health only via hunger/thirst/disease.","S7"),
("G4",r"^4\. Display animates","benchmarks/elecrow/observer_*.hpp",[],"n/a","Partial",P,"C/D","Compiles in CI only; no physical evidence reproduced.","S8"),
("G5",r"^5\. Versioned portable export","storage/byte_codec.hpp (endian-explicit); no export/import tool",["byte_codec.hpp","integrated_checkpoint.hpp"],"PGCI bytes","Partial",P,"R/C","No export/import CLI, no cross-device test, no migration.","S2,S8"),
("G6",r"^6\. Deterministic replay","tools/lab_world.cpp; tools/lab_horizon.hpp:7",["integrated_world.hpp"],"n/a","Partial",BL,"R","Blocked: device profile hits lifetime cap at 44-250 sim-years (P0-2); 5-real-year (~3,650 sim-years) run impossible.","S4","P0-2"),
("G7",r"^7\. Exact device passes 72-hour","none",[],"n/a","Missing",NI,"D","No soak; genesis-trial RAM-only.","S8,S9","P0-6"),
("G8",r"^8\. Update/recovery procedure","maintenance/host_reset.hpp; reset_transaction.hpp",[],"n/a","Missing",NI,"C","Host prototype only; no device firmware update-with-world-preservation test.","S8")]
for g in G: row(g[0],"Acceptance gate",g[1],g[2],g[3],g[4],g[5],g[6],g[7],g[8],g[9],g[10] if len(g)>10 else "")
row("DIV-1","Divergence gate",r"^- Same seed, rules, initial settings","rng.hpp; integer rules",["rng.hpp"],"canonical state","Partial",IU,"R","Host same-seed identity + save/reload verified. Missing: canonical event history (no event log), device equality.","S0,S2")
row("DIV-2","Divergence gate",r"^- Different seeds: run a proposed fixed suite","lab/run_species_audit.py; tools/lab_world.cpp",[],"n/a","Partial",BL,"R","32-seed device suite: 32/32 capacity_stop; outcomes bimodal; fixed device seed.","S5,S9","P0-1,P0-2,P0-3")
row("DIV-3","Divergence gate",r"^- Agree quantitative divergence thresholds","none",[],"n/a","Missing",NI,"D","Thresholds not agreed (owner decision). Proposed metrics in checklist.md.","S9")
row("DIV-4","Divergence gate",r"^- Compare controlled perturbations","none",[],"n/a","Missing",NI,"C","No perturbation harness.","S0,S9")
# ---------------- PB gates ----------------
PBG=[("PB-01",P,"R","wildlife*.hpp, livestock*.hpp, freshwater.hpp","Wildlife irruption/crash (D9); shared food pool (D10).","S7",["wildlife.hpp","livestock.hpp","freshwater.hpp"]),
("PB-02",P,"R/C","terrain_probe.hpp (float FastNoiseLite), hydrology.hpp, regional_weather.hpp","Float terrain generation not cross-platform-qualified; biome not validated on load (P0-7).","S1,S8",["terrain_probe.hpp","hydrology.hpp","regional_weather.hpp"]),
("PB-03",P,"R","discovery.hpp, construction.hpp, skill_book.hpp (isolated)","Founder-only knowledge/building (P0-4); 9-10 runtime techs.","S6",["discovery.hpp","construction.hpp","skill_book.hpp"]),
("PB-04",P,"R/C","integrated_world.hpp single owner, but ~90 macros produce mutually exclusive engines","Probe lattice; mining/careers/skills outside State.","S3",["integrated_world.hpp"]),
("PB-05",P,"R","storage/integrated_checkpoint.hpp, integrated_archive_retirement.hpp (host)","No migration, device never retires history (P0-2), trial unsaveable (P0-6).","S2,S4",["integrated_checkpoint.hpp","integrated_archive_retirement.hpp"]),
("PB-06",P,"R","lab/*, tools/lab_world.cpp","Suite exists; results degenerate; thresholds missing.","S9",[]),
("PB-07",P,"C/D","benchmarks/elecrow/observer_*","Compile-only CI; physical evidence not reproduced.","S8",[]),
("PB-08",NI,"D","n/a","Release candidate approval not started.","S9",[])]
for pid,st,ev,impl,gap,step,hs in PBG: row(pid,"Pre-beta gate",("docs/PRE_BETA_GATE.md",rf"\[ \] {pid}"),impl,hs,"see impl",st,st,ev,gap,step,"P0-2,P0-6" if pid=="PB-05" else "P0-4" if pid=="PB-03" else "P0-7" if pid=="PB-02" else "")
# ---------------- LONG / ALT ----------------
row("LONG-01","Strategic",r"LONG-01","n/a (strategic)",[],"n/a","n/a",NI,"D","~4000 living target is a capacity target, not a population quota; device default capacity 254 living / 512 lifetime.","S4,S8","P0-2")
row("LONG-02","Strategic",r"LONG-02","discovery cadence; lab acceleration",["discovery.hpp"],"n/a","n/a",P,"R","Milestone distributions unmeasurable while progress halts at 9 techs.","S6,S9","P0-4")
row("LONG-03","MVP item",r"LONG-03 — Standalone Elecrow first","integrated_sd.cpp; storage/fat_identified_slots.hpp; no device retirement",["integrated_archive_retirement.hpp"],"archive","Partial",BL,"R","Blocked by lifetime cap + 3.3 s blocking saves (D12).","S4,S8","P0-2")
row("ALT-01","Strategic",r"HW-ALT-01","n/a",[],"n/a","n/a","Deferred","D","Optional, deferred by owner; keep core portable.","n/a")
# ---------------- BASIC survival audit ----------------
BAS={"01":("wildlife_budget.hpp",P,"Feeding every 600 ticks; units/cadence audit pending."),"02":("wildlife_budget_movement.hpp",P,"Escape profile isolated/trial only."),
"03":("daily_subsistence.hpp",P,"Daily subsistence T-only (#error in checkpoint)."),"04":("wildlife_breeding.hpp",P,"No gestation/maturation; group-split inflation (D9)."),
"05":("wildlife_condition.hpp",P,"Shared ration weights; predators always succeed."),"06":("livestock.hpp",P,"Founder-only husbandry."),
"07":("freshwater.hpp",P,"Static drainage habitat proxy."),"08":("survival.hpp",P,"Infant care limited; deprivation-only deaths dominate (99.6%)."),
"09":("world_admission.hpp",P,"No pre-founding equilibration."),"10":("terrain_renewal.hpp",P,"No land-use recovery transaction.")}
for k,(h,st,gap) in BAS.items(): row(f"BASIC-{k}","Survival audit",("docs/BASIC_SURVIVAL_AUDIT.md",rf"BASIC-{k}"),f"core/{h}",[h],"see header",st,st,"C",gap,"S7" if k not in("08",) else "S5")
# ---------------- PX / OBS / BLD / ECO / WF from MVP.md, evidence from phase-1 audit ----------------
import re as _re
_p1 = {}
for l in (pathlib.Path("/workspace/audits/PocketGenisis_audit_2026-11-30.md")).read_text().splitlines():
    m = _re.match(r"^\| ((?:PX|OBS|BLD|ECO|WF)-[A-Z0-9]+) \| ([^|]+)\| ([^|]+)\| ([^|]+)\| ([^|]+)\|", l)
    if m: _p1[m.group(1)] = [x.strip() for x in m.groups()[1:]]
def _st(s):
    s=s.lower()
    if s.startswith("implemented"): return IU
    if s.startswith("partial"): return P
    return NI
# id: (headers, fields, gap/exit, step, p0)
X = {
"PX-01":(["population.hpp","genealogy.hpp"],"Citizen.id,parent1/2,guardian_id","Stable IDs ok; IDs tied to capacity (next_citizen_id==living+dead+3, population.hpp:152). Exit: monotone u64 IDs independent of storage.","S4","P0-2"),
"PX-02":(["survival.hpp"],"Citizen.hunger,thirst; Tile.food,water","Mechanic verified. Exit: daily-ration calibration (calibration.md) + cohort evidence.","S5",""),
"PX-03":(["fatigue.hpp"],"Citizen.fatigue,rest_intent","No diurnal sleep cycle. Exit: day/night phase from tick, sleep need.","S5",""),
"PX-04":(["reproductive_drive.hpp","lifecycle.hpp"],"Citizen.reproductive_drive; pregnancies","Drive exists; global lottery caps births (p0_01). Exit: per-pair hazard.","S5","P0-1"),
"PX-05":(["utility_ai.hpp"],"(none persisted)","utility_ai isolated. Exit: bounded need vector persisted per Pixel.","S6",""),
"PX-06":(["survival.hpp","survival_priority.hpp"],"Citizen.action","Fixed priority cascade. Exit: utility selection with seeded tie-break.","S6",""),
"PX-07":(["reproductive_drive.hpp"],"reproductive_drive","Sparse +8 / crowded -4 exists; effect swamped by world-wide lottery.","S5","P0-1"),
"PX-08":(["crowding.hpp"],"(derived)","Effect not observable under birth ceiling.","S5","P0-1"),
"PX-09":(["regional_weather.hpp","disease.hpp"],"weather cache; DiseaseState","No exposure/injury/disaster causes in D.","S7",""),
"PX-10":(["terrain_resources.hpp","world_admission.hpp"],"minerals.deposits","Exploration limited.","S7",""),
"PX-11":(["wildlife_food.hpp","terrain_renewal.hpp"],"Tile.food shared","Human food = wildlife forage pool (D10).","S7",""),
"PX-12":(["wildlife.hpp","wildlife_breeding.hpp"],"wildlife::Wildlife","Not food-limited breeding; 7/32 global extinctions by yr 2.","S7",""),
"PX-13":(["settlement.hpp","construction.hpp","agriculture.hpp"],"sites[17]","17 fixed slots, founder-only builders.","S6","P0-4"),
"PX-14":(["livestock.hpp","freshwater.hpp"],"animals, fish","Founder-only husbandry.","S6","P0-4"),
"PX-15":(["discovery.hpp"],"knowledge","Uniform random pick, founder-only.","S6","P0-4"),
"PX-16":(["population.hpp","integrated_world.hpp"],"all","Replay ok; full validation every tick (D17).","S2",""),
"PX-17":([],"n/a","Lab tooling; degenerate equilibria.","S9","P0-1"),
"PX-18":([],"n/a","Short-run SD evidence only.","S8","P0-6"),
"PX-19":(["terrain_resources.hpp"],"Tile.wood,stone","No felling labour.","S7",""),
"PX-20":(["terrain_resources.hpp"],"minerals","Prospecting not in runtime.","S7",""),
"PX-21":(["mining_work.hpp"],"(isolated)","Isolated; #error blocks persistence.","S6",""),
"PX-22":(["copper_work.hpp"],"(isolated)","Isolated.","S6",""),
"PX-23":(["terrain_renewal.hpp","soil_fertility.hpp"],"tiles, crops.nutrients","Partial.","S7",""),
"PX-24":(["terrain_resources.hpp"],"(lab-only advanced geology)","#error PG_ADVANCED_GEOLOGY_LAB_PROBE.","S7",""),
"PX-25":([],"n/a","Missing (late science).","Deferred",""),
"PX-26":(["soil_fertility.hpp","manure_work.hpp"],"crops.nutrients, organic","Partial (in D).","S7",""),
"PX-27":([],"n/a","No disasters.","S7",""),
"PX-28":(["lifecycle.hpp","inherited_capability.hpp"],"personality, resistance, capabilities(T)","Capabilities T-only.","S3",""),
"PX-29":(["ore_logistics.hpp"],"(isolated)","Isolated.","S6",""),
"PX-30":([],"n/a","Missing.","Deferred",""),
"PX-31":(["knowledge_continuity.hpp"],"(isolated)","Knowledge loss impossible (founder-only).","S6","P0-4"),
"PX-32":(["discovery.hpp"],"knowledge","Halts after 9 techs.","S6","P0-4"),
"PX-33":(["world_admission.hpp"],"founding","Mechanic verified.","S1",""),
"PX-34":(["world.hpp"],"personality[6]","No memories.","S6",""),
"PX-35":([],"n/a","Missing.","S6",""),
"PX-36":(["utility_ai.hpp"],"(isolated)","Isolated.","S6",""),
"PX-37":(["mortality.hpp"],"archive","No event history.","S2",""),
"PX-38":(["discovery.hpp"],"knowledge","Founder<->founder teaching only.","S6","P0-4"),
"PX-39":([],"n/a","Missing.","Deferred",""),
"PX-40":([],"lab/technology_catalog.json","runtime_enabled 0.","S6",""),
"PX-41":(["discovery.hpp"],"knowledge","Deadlock after 9 techs.","S6","P0-4"),
"PX-42":(["discovery.hpp","autosave_clock.hpp"],"cadence","Cadence changes outcomes (D8).","S6",""),
"PX-43":([],"n/a","Lab + determinism ok.","S0",""),
"PX-44":([],"n/a","Calibration gaps (calibration.md).","S5",""),
"PX-45":(["discovery.hpp"],"knowledge","Fire/tools/shelter/cooking/storage only.","S6",""),
"PX-46":(["inherited_capability.hpp"],"capabilities (T)","T-only, not persistable.","S3","P0-6"),
"PX-47":(["knowledge_continuity.hpp"],"(isolated)","Isolated.","S6","P0-4"),
"PX-48":(["exceptional_fall.hpp"],"(lab)","Lab-only.","S7",""),
"PX-49":(["integrated_world.hpp"],"Observation (last event only)","No event log.","S2",""),
"PX-50":([],"archive","Resident death list capped 512.","S4","P0-2"),
"PX-51":([],"n/a","Device pages only.","S8",""),
"PX-52":([],"n/a","Missing.","Deferred",""),
"PX-53":(["integrated_checkpoint.hpp"],"PGCI","T unsaveable; no event log.","S2,S3","P0-6"),
"PX-54":(["terrain_renewal.hpp","wildlife_forage.hpp"],"forage_stock (T)","Rooted forage T-only.","S7",""),
"PX-55":(["construction_tools.hpp"],"implements","Most techs only unlock buildings.","S6",""),
"PX-56":(["building_upkeep.hpp","housing_occupancy.hpp"],"upkeep, residences (B/T)","Not in D.","S3",""),
"OBS-01":([],"telemetry","Serial JSON after verified save.","S8",""),
"OBS-02":([],"n/a","No relay.","S8",""),"OBS-03":([],"n/a","No dashboard.","S8",""),"OBS-04":([],"n/a","No event IDs.","S2",""),
"OBS-05":([],"n/a","Missing.","S8",""),"OBS-06":([],"n/a","On/off equality unproven on device.","S8",""),
"BLD-01":(["construction.hpp"],"sites[17]","Slot = ID, reused (D16).","S6",""),
"BLD-02":(["housing_occupancy.hpp"],"residences","B/T only.","S3",""),
"BLD-03":(["building_responsibility.hpp"],"upkeep.roles","T only.","S6",""),
"BLD-04":(["world.hpp"],"action","One-action-per-tick not global.","S2",""),
"BLD-05":(["construction_tools.hpp"],"implements[2]","2 founder tools.","S6","P0-4"),
"BLD-06":([],"n/a","Device pages.","S8",""),
"BLD-07":(["integrated_checkpoint.hpp"],"layout v1..8","No migration.","S2",""),
}
for pid,(hs,fields,gap,step,p0) in X.items():
    t,stx,ev,how = _p1.get(pid,["","","",""])
    row(pid,pid.split("-")[0],rf"\[ \] {pid}\b",ev,hs,fields,stx,_st(stx),how,gap,step,p0)
ECO=[("ECO-L284",r"\[ \] Prospecting:","Prospecting not in runtime"),("ECO-L285",r"\[ \] Extraction careers:","career_policy/mining isolated"),
("ECO-L289",r"\[ \] Infrastructure: constructed mines","No mines/quarries in State"),("ECO-L292",r"\[ \] Material economy:","No conserved inventory chain"),
("ECO-L297",r"\[ \] Need-driven research:","Uniform random research pick"),("ECO-L300",r"\[ \] Forest lifecycle:","Wood is a renewing tile number"),
("ECO-L302",r"\[ \] Qualification: demonstrate autonomous miner","Not started")]
for pid,rx,gap in ECO:
    t,stx,ev,how=_p1.get(pid,["","Missing","",""])
    row(pid,"Resource economy",rx,ev or "n/a",["mining_work.hpp","ore_logistics.hpp"] if "L28" in pid or "L292" in pid else ["discovery.hpp"] if pid=="ECO-L297" else [],"n/a",stx,_st(stx),how or "C",gap,"S6")
WF=[("WF-L579",r"\[ \] Show earned progression"),("WF-L581",r"\[ \] Test output gains"),("WF-L583",r"\[ \] Compare occupation/task injury"),("WF-L587",r"\[ \] Controlled mine collapse"),("WF-L593",r"\[ \] Persist career/skill/exposure")]
for pid,rx in WF:
    t,stx,ev,how=_p1.get(pid,["","Missing","",""])
    row(pid,"Workforce",rx,ev,["career_policy.hpp","skill_book.hpp"],"(isolated)",stx,_st(stx),how,"Careers/skills isolated; #error PG_SKILLS_PROBE in checkpoint.","S6")
# ---------------- Doc-stated subsystem contracts ----------------
CT = {"AGRICULTURE":["agriculture.hpp"],"ANNUAL_SENESCENCE":["senescence.hpp"],"CONSTRUCTION":["construction.hpp","construction_work.hpp"],
"CONSTRUCTION_RESUME":["construction.hpp"],"COOKING":["cooking.hpp"],"CORE":["world.hpp","rng.hpp","survival.hpp","population.hpp"],
"CROP_LOSS":["crop_loss.hpp"],"DAILY_SUBSISTENCE":["daily_subsistence.hpp"],"DEPRIVATION":["deprivation.hpp"],"DISCOVERY":["discovery.hpp","discovery_work.hpp"],
"ECOLOGICAL_EQUILIBRIUM":["wildlife_budget.hpp","wildlife_condition.hpp"],"FAMILY_PROVISIONING":["care.hpp","portable_supplies.hpp"],
"FOOD_PRESERVATION":["food_batch_ledger.hpp","food_store.hpp"],"FRESHWATER":["freshwater.hpp","freshwater_habitat.hpp"],"HABITAT_ECOLOGY":["wildlife_habitat.hpp"],
"HOUSING":["housing_occupancy.hpp","settlement.hpp"],"HYDROLOGY":["hydrology.hpp"],"IRRIGATION":["irrigation.hpp"],"KNOWLEDGE_CONTINUITY":["knowledge_continuity.hpp"],
"LIVESTOCK":["livestock.hpp","livestock_integration.hpp"],"MANURE":["manure_store.hpp","manure_work.hpp"],"MULTI_FIELD":["multi_field.hpp"],
"NATURAL_BALANCE_MORTALITY":["natural_balance_mortality.hpp"],"NATURAL_RESOURCES":["terrain_resources.hpp","mining_work.hpp"],
"PIXEL_ATTRIBUTE":["inherited_capability.hpp"],"PIXEL_DRIVES":["reproductive_drive.hpp","utility_ai.hpp"],"PIXEL_ECONOMY":["labor_demand.hpp","career_policy.hpp"],
"PIXEL_IDENTITY_HALL_OF_FAME":["pixel_profile.hpp"],"REGIONAL_WEATHER":["regional_weather.hpp"],"SETTLEMENT":["settlement.hpp"],
"SHELTER":["shelter.hpp","shelter_condition.hpp"],"SKILL":["skill_book.hpp","skill_lesson.hpp"],"SOIL_FERTILITY":["soil_fertility.hpp"],
"STORAGE":["integrated_checkpoint.hpp","host_identified_slots.hpp","integrated_archive_retirement.hpp"],"SURVIVAL_PRIORITY":["survival_priority.hpp"],
"TERRAIN_PROBE":["terrain_probe.hpp"],"UTILITY_AI":["utility_ai.hpp"],"WILDLIFE_BALANCE":["wildlife_budget.hpp","wildlife_breeding.hpp"],
"WILDLIFE":["wildlife.hpp"],"WORLD_ADMISSION":["world_admission.hpp"],"OBSERVATORY":[],"PHYSICAL_SCALE":["world.hpp"],"DATA_SCHEMA":["world.hpp","integrated_world.hpp"]}
def _ctstatus(hs):
    ps=[prof(h) for h in hs] or ["n/a"]
    core=[h for h in hs if h.endswith(".hpp") and (REPO/"core"/h).exists()]
    if any("D" in p.split("+") for p in ps): return IU,"In default persistable profile (D); tests pass (R). Release acceptance not proven."
    if any("B" in p.split("+") for p in ps): return IU,"Only in civilization-beta persistable env (layout v6-8/rules 9-15); not in D."
    if any(p in("T","NB","T+NB") for p in ps): return P,"Experimental: genesis-trial/lab only; checkpoint #error blocks persistence."
    if ps==["n/a"]: return P,"No executable component in repo for this contract."
    return P,"Isolated fixture only (no runtime profile includes it)."
for name,hs in CT.items():
    st,gap=_ctstatus(hs)
    doc=f"docs/{name}_CONTRACT.md" if (REPO/f"docs/{name}_CONTRACT.md").exists() else f"docs/{name}.md"
    row(f"CT-{name}","Subsystem contract",(doc,r"(?i)\b(must|shall|never|required|no )\b"),";".join(f"core/{h}" if (REPO/'core'/h).exists() else f"storage/{h}" for h in hs) or "n/a",hs,"see header","n/a",st,"R/C",gap,
        "S3" if st==P and "Experimental" in gap else "S6" if "Isolated" in gap else "S2")
