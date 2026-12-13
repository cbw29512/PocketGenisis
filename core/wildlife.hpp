#pragma once
#include "world.hpp"
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
#include "annual_world_policy.hpp"
#endif
#include "wildlife_breeding.hpp"
#ifdef PG_LAB_HARVEST_EVIDENCE
#include "animal_harvest_evidence.hpp"
#endif
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
#if !defined(PG_LAB_HARVEST_EVIDENCE) || !defined(PG_WILDLIFE_CAUSE_EVIDENCE)
#error "Raw hides require harvest provenance and species counters"
#endif
#include "raw_hide_store.hpp"
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
#include "wildlife_condition.hpp"
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
#include "wildlife_forage.hpp"
#endif
#ifdef PG_HABITAT_ECOLOGY_PROBE
#include "wildlife_habitat.hpp"
#endif
#include <algorithm>

namespace genesis::wildlife {
// Disposable sidecar: explicit ecology state, no changes to existing World saves.
inline constexpr unsigned group_limit=64, meat_limit=100;
// Local ecology cadence is independent of the human simulation clock.
// Preserve the original benchmark rules; the combined civilization uses
// a provisional slower consumption/breeding candidate pending calibration.
struct Cadence {
    std::uint64_t feeding,breeding;
    // Zero inherits the ordinary interval, retaining older profile behavior.
    std::uint64_t predator_breeding{};
    bool prey_avoidance{};
};
inline constexpr Cadence original_cadence{60,600};
inline constexpr Cadence sustainable_candidate{600,3600};
inline constexpr Cadence predator_candidate{600,3600,10800,true};
inline bool valid_cadence(Cadence c) noexcept {
    return c.feeding&&c.breeding&&c.feeding%60==0&&c.breeding%c.feeding==0&&
        (!c.predator_breeding||(c.predator_breeding>=c.breeding&&c.predator_breeding%c.feeding==0));
}
inline constexpr std::array<unsigned,5> yield{{6,2,5,8,2}};
struct WildlifeTile {
    std::array<std::uint16_t,species_count> count{};
    std::uint16_t meat{};
#ifdef PG_WILDLIFE_AGE_PROBE
    std::array<std::uint8_t,species_count> young{},older_young{};
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
    std::array<std::uint16_t,species_count> food_reserve{},water_reserve{};
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
    std::uint16_t forage_stock{};
#endif
};
struct Wildlife {
#ifdef PG_ELECROW_GENESIS_TRIAL
    // Default-construct tile records in place, without expanding 6000
    // aggregate literals. Primitive developed flags must still start at zero.
    __attribute__((noinline)) Wildlife() noexcept : developed{} {}
#endif
    std::array<WildlifeTile,std::size_t(width)*height> tiles;
    // Explicit land-use input; a crowd is not automatically a city.
    std::array<std::uint8_t,std::size_t(width)*height> developed;
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    hides::Store raw_hides{};
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
    std::uint64_t forage_grown{},forage_cleared{};
#endif
};
struct Totals {
#ifdef PG_WILDLIFE_ENCOUNTER_PROBE
    std::uint64_t hunt_attempts{},hunt_successes{},hunt_energy{},hunt_unused{};
#endif
    std::uint64_t births{}, deaths{}, hunted{}, meals{}, food{}, water{}, predation{}, spoiled{}, migrated{}, displaced_deaths{},meat_created{};
#ifdef PG_ROOTED_FORAGE_PROBE
    std::uint64_t forage_eaten{};
#endif
#ifdef PG_WILDLIFE_ACCESS_PROBE
    std::uint64_t water_excursion{};
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
    // Laboratory-only aggregate counters; no per-tile allocation.
    struct Causes {std::uint64_t births{},predation{},hunted{},displaced{},food{},water{},both{},unclassified{};};
    std::array<Causes,species_count> by_species{};
#endif
};
inline void initialize(Wildlife& state,std::uint64_t seed) noexcept {
    Rng rng{seed^0x57494c444c494645ULL};
    state.developed.fill(0);
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    state.raw_hides={};
#endif
#ifdef PG_ROOTED_FORAGE_PROBE
    state.forage_grown=state.forage_cleared=0;
#endif
    for(auto& tile:state.tiles) {
        tile=WildlifeTile{};
        for(std::size_t k=0;k<species_count;++k) {
            std::uint32_t roll{};
            rng.bounded(k<wolf?16u:64u,roll);
            if(!roll) tile.count[k]=k<wolf?4:2;
        }
    }
}
inline std::uint64_t population(const Wildlife& state) noexcept {
    std::uint64_t n=0;
    for(const auto& tile:state.tiles) for(auto count:tile.count) n+=count;
    return n;
}
inline bool valid(const Wildlife& state) noexcept {
    for(std::size_t i=0;i<state.tiles.size();++i) {
        const auto& tile=state.tiles[i];
        if(state.developed[i]>1||tile.meat>meat_limit) return false;
#ifdef PG_ROOTED_FORAGE_PROBE
        if(tile.forage_stock>forage::limit)return false;
#endif
        for(auto count:tile.count) if(count>group_limit) return false;
#ifdef PG_WILDLIFE_AGE_PROBE
        for(std::size_t k=0;k<species_count;++k)
            if(unsigned(tile.young[k])+tile.older_young[k]>tile.count[k])return false;
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
        for(std::size_t k=0;k<species_count;++k){
            const auto need=tile.count[k]*ration_weights[k];
            if(tile.food_reserve[k]>need*condition::food_pulses||
               tile.water_reserve[k]>need*condition::water_pulses)return false;
        }
#endif
    }
    return true;
}
// Consume shared vegetation/water; return the number that can be supported.
inline unsigned graze(Tile& resources,unsigned requested,Totals& out) noexcept {
    const auto fed=std::min({requested,unsigned(resources.food),unsigned(resources.water)});
    resources.food-=fed;resources.water-=fed;
    out.food+=fed;out.water+=fed;
    return fed;
}
// Predators can only consume actual living prey, using stable species order.
inline unsigned prey(WildlifeTile& tile,Tile& resources,unsigned requested,Totals& out) noexcept {
    const auto limit=std::min(requested,unsigned(resources.water));
    unsigned fed=0;
    for(std::size_t k=0;k<wolf&&fed<limit;++k) {
        const auto eaten=std::min(limit-fed,unsigned(tile.count[k]));
#ifdef PG_WILDLIFE_CONDITION_PROBE
        condition::remove(tile,k,eaten);
#else
        tile.count[k]-=eaten;
#endif
        fed+=eaten;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        out.by_species[k].predation+=eaten;
#endif
    }
    resources.water-=fed;out.water+=fed;out.predation+=fed;out.deaths+=fed;
    return fed;
}
inline unsigned feed(WildlifeTile& tile,Tile& resources,std::size_t k,unsigned requested,Totals& out) noexcept {
    if(k<wolf) return graze(resources,requested,out);
    const auto fed=prey(tile,resources,requested,out);
    return k==bear?fed+graze(resources,requested-fed,out):fed;
}
// Shared group reproduction request for wild and managed animals.
inline unsigned offspring_request(unsigned surviving,unsigned capacity) noexcept {
    return surviving<2||surviving>=capacity?0:std::min(capacity-surviving,std::max(1u,surviving/4));
}
#ifdef PG_WILDLIFE_BUDGET_PROBE
} // namespace genesis::wildlife
#include "wildlife_budget.hpp"
namespace genesis::wildlife {
#endif
// One feeding transaction per group. Newborns require actual additional
// resources; predators may have a separate, slower reproduction interval.
inline void pulse_species(WildlifeTile& tile,Tile& resources,bool breeding,
                          bool predator_breeding,Totals& out,
                          std::uint64_t candidate_tick=0,std::size_t tile_index=0
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
                          ,unsigned annual_birth_percent=100
#endif
                          ) noexcept {
    if(tile.meat) {--tile.meat;++out.spoiled;}
#ifdef PG_WILDLIFE_BUDGET_PROBE
    if(candidate_tick){budget::pulse(tile,resources,out,candidate_tick,tile_index
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
        ,annual_birth_percent
#endif
        );return;}
#endif
    for(std::size_t k=0;k<species_count;++k) {
        const auto before=unsigned(tile.count[k]);
        if(!before) continue;
        const auto fed=feed(tile,resources,k,before,out);
        unsigned surviving=fed;
#ifdef PG_WILDLIFE_TOLERANCE_PROBE
        // Aggregate fractional mortality; no individual starvation clocks.
        // Stable phases spread rounding across repeated feeding opportunities.
        if(candidate_tick){
            const auto unfed=before-fed;
            const auto phase=(candidate_tick/600+tile_index+k)%8;
            const auto lost=unfed/8+unsigned(phase<unfed%8);
            surviving=before-lost;
        }
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
        condition::remove(tile,k,before-surviving);
#else
        tile.count[k]=static_cast<std::uint16_t>(surviving);
#endif
        out.deaths+=before-surviving;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        out.by_species[k].unclassified+=before-surviving;
#endif
        const bool due=candidate_tick?breeding_due(k,candidate_tick,tile_index):
                       (k<wolf?breeding:predator_breeding);
        if(due&&surviving>=2
#ifdef PG_WILDLIFE_TOLERANCE_PROBE
           &&(!candidate_tick||fed==before)
#endif
           ) {
            const auto requested=candidate_tick?candidate_offspring(surviving,group_limit,k):
                                 offspring_request(surviving,group_limit);
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
            const auto adjusted=std::min(group_limit-surviving,
                annual_world::recruitment(requested,annual_birth_percent,candidate_tick,tile_index,k));
            const auto born=feed(tile,resources,k,adjusted,out);
#else
            const auto born=feed(tile,resources,k,requested,out);
#endif
            tile.count[k]+=born;out.births+=born;
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
            out.by_species[k].births+=born;
#endif
        }
    }
}
inline void pulse(WildlifeTile& tile,Tile& resources,bool breeding,Totals& out) noexcept {
    pulse_species(tile,resources,breeding,breeding,out);
}
// One authoritative animal removal and finite meat output. A paid
// production action does not record a meal; ordinary survival separately
// consumes existing meat after the same physical harvest.
inline bool harvest_prey(WildlifeTile& tile,Totals& out
#ifdef PG_LAB_HARVEST_EVIDENCE
                     ,harvest::Receipt* receipt=nullptr
#endif
                     ) noexcept {
#ifdef PG_LAB_HARVEST_EVIDENCE
    if(receipt)*receipt={};
#endif
    for(std::size_t k=0;k<wolf;++k) {
        if(!tile.count[k]||unsigned(tile.meat)+yield[k]>meat_limit) continue;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(out.meat_created>UINT64_MAX-yield[k]||out.hunted==UINT64_MAX||out.deaths==UINT64_MAX||
           out.by_species[k].hunted==UINT64_MAX)return false;
#endif
#ifdef PG_WILDLIFE_CONDITION_PROBE
        condition::remove(tile,k,1);
#else
        --tile.count[k];
#endif
        tile.meat+=yield[k];out.meat_created+=yield[k];++out.hunted;++out.deaths;
#ifdef PG_LAB_HARVEST_EVIDENCE
        if(receipt){
            receipt->species=static_cast<Species>(k);
            receipt->animals_before=unsigned(tile.count[k])+1;
            receipt->animals_after=tile.count[k];receipt->meat_added=yield[k];
        }
#endif
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
        ++out.by_species[k].hunted;
#endif
        return true;
    }
    return false;
}
// Consume stored meat before trying a new hunt; preserve ordinary survival.
inline bool take_meat(WildlifeTile& tile,Totals& out,bool allow_hunt
#ifdef PG_LAB_HARVEST_EVIDENCE
                     ,harvest::Receipt* receipt=nullptr
#endif
                     ) noexcept {
#ifdef PG_LAB_HARVEST_EVIDENCE
    if(receipt)*receipt={};
#endif
    if(!tile.meat&&allow_hunt)(void)harvest_prey(tile,out
#ifdef PG_LAB_HARVEST_EVIDENCE
                                              ,receipt
#endif
                                              );
    if(!tile.meat) return false;
    --tile.meat;++out.meals;return true;
}
inline void hunt(Citizen& c,WildlifeTile& tile,std::uint64_t tick,Totals& out,bool developed=false) noexcept {
    if(!c.health||c.action!=Action::idle||c.hunger<24||life_stage(c,tick)!=LifeStage::adult) return;
    if(take_meat(tile,out,!developed)) {
        c.hunger=static_cast<std::uint8_t>(c.hunger-12);
        c.action=Action::eat;
    }
}
} // namespace genesis::wildlife
#include "wildlife_movement.hpp"
#ifdef PG_WILDLIFE_ACCESS_PROBE
#if !defined(PG_WILDLIFE_CONDITION_PROBE) || !defined(PG_ROOTED_FORAGE_PROBE) || !defined(PG_WILDLIFE_BUDGET_PROBE)
#error "Water access requires condition, rooted forage and budget profiles"
#endif
#include "wildlife_water_access.hpp"
#endif
#ifdef PG_HABITAT_ECOLOGY_PROBE
#include "wildlife_recolonization.hpp"
#endif
namespace genesis::wildlife {
// Caller must first complete a validated human tick. No new RNG draws.
#ifdef PG_HABITAT_ECOLOGY_PROBE
template<class Habitat=AnyHabitat>
#endif
inline void advance(World& w,Wildlife& state,Totals& out,Cadence cadence=original_cadence,bool legacy_hunting=true
#ifdef PG_HABITAT_ECOLOGY_PROBE
                    ,const Habitat& habitat={}
#endif
                    ) noexcept {
    if(!valid_cadence(cadence)||!w.tick) return;
    auto act=[&](Citizen& c) noexcept {
        const auto i=std::size_t(c.y)*width+c.x;
        hunt(c,state.tiles[i],w.tick,out,state.developed[i]!=0);
    };
    if(legacy_hunting) {
        for(auto& c:w.founders) act(c);
        for(std::size_t i=0;i<w.descendant_count;++i) act(w.descendants[i]);
    }
    if(w.tick%60) return;
#ifdef PG_HABITAT_ECOLOGY_PROBE
    migrate_habitat(w,state,out,habitat,cadence.prey_avoidance);
#else
    migrate(w,state,out,cadence.prey_avoidance);
#endif
#ifdef PG_WILDLIFE_ACCESS_PROBE
    if(w.tick%cadence.feeding==0)access::drinking_excursions(w,state,out);
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
    // No breeding calculations on ordinary meat-spoilage/movement pulses.
    const auto annual_birth_percent=w.tick%cadence.feeding==0?
        annual_policy::rates_at(w.seed,w.tick).wild_births:100u;
#endif
    for(std::size_t i=0;i<state.tiles.size();++i) {
        auto& tile=state.tiles[i];
#ifdef PG_HABITAT_ECOLOGY_PROBE
        if(!state.developed[i])for(std::size_t k=0;k<species_count;++k){
            if(!habitat(i,k)){
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
                out.by_species[k].displaced+=tile.count[k];
#endif
                out.deaths+=tile.count[k];out.displaced_deaths+=tile.count[k];
#ifdef PG_WILDLIFE_CONDITION_PROBE
                condition::remove(tile,k,tile.count[k]);
#else
                tile.count[k]=0;
#endif
            }
        }
#endif
        if(state.developed[i]) {
#ifdef PG_ROOTED_FORAGE_PROBE
            state.forage_cleared+=tile.forage_stock;tile.forage_stock=0;
#endif
            // Habitat loss is accounted for explicitly; animals that cannot
            // escape this local pulse cannot feed or breed on developed land.
            for(std::size_t k=0;k<species_count;++k) {
                auto& n=tile.count[k];
#ifdef PG_WILDLIFE_CAUSE_EVIDENCE
                out.by_species[k].displaced+=n;
#endif
                out.deaths+=n;out.displaced_deaths+=n;
#ifdef PG_WILDLIFE_CONDITION_PROBE
                condition::remove(tile,k,n);
#else
                n=0;
#endif
            }
            if(tile.meat) {--tile.meat;++out.spoiled;}
        } else if(w.tick%cadence.feeding==0) {
            const auto predator_interval=cadence.predator_breeding?cadence.predator_breeding:cadence.breeding;
            pulse_species(tile,w.tiles[i],w.tick%cadence.breeding==0,
                          w.tick%predator_interval==0,out
#ifdef PG_WILDLIFE_BREEDING_PROBE
                          ,cadence.feeding==candidate_feeding_ticks?w.tick:0,i
#elif defined(PG_ANNUAL_WORLD_EVENT_PROBE)
                          ,0,i
#endif
#ifdef PG_ANNUAL_WORLD_EVENT_PROBE
                          ,annual_birth_percent
#endif
                          );
        } else if(tile.meat) {
            // Preserve the existing minute-by-minute meat spoilage schedule.
            --tile.meat;++out.spoiled;
        }
    }
}
} // namespace genesis::wildlife
