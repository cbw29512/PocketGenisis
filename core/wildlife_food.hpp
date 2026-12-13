#pragma once
#include "wildlife.hpp"
#include "cooking.hpp"
#include "freshwater.hpp"
#ifdef PG_FOOD_MOISTURE_PROBE
#include "food_moisture.hpp"
#endif

namespace genesis::wildlife {
// Candidate food policy, no new individual state or RNG. Existing meat
// is usable at any local site. Take prey only when plants are scarce.
inline constexpr unsigned hunting_food_threshold=24;
struct MealPolicy {
    cooking::MealPolicy cooked;
    Wildlife& wild;
    Totals& totals;
    freshwater::State* fish=nullptr;
    bool operator()(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        return cooked(w,recipient,provider);
    }
    void after_food(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        cooked.after_food(w,recipient,provider);
    }
};
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
inline void after_water(World& w,Citizen& recipient,const Citizen& provider,const MealPolicy& policy) noexcept {
    policy.cooked.treat_water(w,recipient,provider);
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool issue_service_ration(World& w,Citizen& c,const MealPolicy& policy) noexcept {
    return cooking::issue_service_ration(w,c,policy.cooked);
}
#endif
#ifdef PG_STORE_USE_PROBE
inline bool allow_portable_food(const World& w,const Citizen& c,const MealPolicy& policy) noexcept {
    return cooking::allow_portable_food(w,c,policy.cooked);
}
#endif
inline bool hunter(const Citizen& c,std::uint64_t tick) noexcept {
    return c.health>=50&&c.action==Action::idle&&life_stage(c,tick)==LifeStage::adult;
}
inline bool prey_available(const WildlifeTile& t) noexcept {
    for(std::size_t k=0;k<wolf;++k) if(t.count[k]) return true;
    return false;
}
// ADL extension for care.hpp. Stored meat can feed a dependent, but
// only an independently hungry eligible adult can take wild prey.
inline bool preferred_food(World& w,Citizen& recipient,const Citizen& provider,
                           const MealPolicy& policy) noexcept {
    if(recipient.hunger<12||recipient.action!=Action::idle||
       !provider.health||distance_between(recipient,provider)>1) return false;
    const auto i=std::size_t(provider.y)*width+provider.x;
    if(i>=w.tiles.size()) return false;
    const bool allowed=recipient.id==provider.id&&hunter(provider,w.tick)&&
                       !policy.wild.developed[i]&&w.tiles[i].food<=hunting_food_threshold;
    // Existing meat first; fish before taking a new terrestrial animal.
    if(take_meat(policy.wild.tiles[i],policy.totals,false)) {
        satisfy_need(recipient,false);return true;
    }
    if(policy.fish&&recipient.id==provider.id&&hunter(provider,w.tick)&&
       w.tiles[i].food<=hunting_food_threshold&&freshwater::catch_from_shore(w,*policy.fish,i)) {
        satisfy_need(recipient,false);
#ifdef PG_FOOD_MOISTURE_PROBE
        // The fish was actually removed from its habitat; its intrinsic
        // moisture reduces thirst without withdrawing extra tile water.
        hydration::after_paid_meal(recipient,hydration::MealSource::freshly_caught_fish);
#endif
        return true;
    }
#ifdef PG_LAB_HARVEST_EVIDENCE
    harvest::Receipt receipt{};
    if(!take_meat(policy.wild.tiles[i],policy.totals,allowed,&receipt)) return false;
    if(receipt.species!=species_count){
        receipt.tick=w.tick;receipt.actor=provider.id;receipt.tile=i;
        receipt.source=harvest::Source::wild;harvest::record(receipt);
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
        hides::record(policy.wild.raw_hides,i,receipt.species,w.tick);
#endif
    }
#else
    if(!take_meat(policy.wild.tiles[i],policy.totals,allowed)) return false;
#endif
    satisfy_need(recipient,false);return true;
}
// ADL extension for survival.hpp. Search only the original Manhattan
// neighborhood; movement and consumption are distinct actual actions.
inline ResourceTarget seek_food(const World& w,const Citizen& c,const MealPolicy& policy) noexcept {
    const auto local=find_local_resource(w,c.x,c.y,[&](std::size_t i,const Tile& t) noexcept {
        return t.food>0||policy.wild.tiles[i].meat>0||
               (hunter(c,w.tick)&&((policy.fish&&freshwater::available_from_shore(w,*policy.fish,i))||
                                   (!policy.wild.developed[i]&&prey_available(policy.wild.tiles[i]))));
    },awareness_radius(c,w.tick));
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Only a remembered paid observation is a fallback. Do not peek at
    // a remote tile's present animals; the track can have gone stale.
    if(!local.found&&hunter(c,w.tick)&&c.remembered.prey&&
       w.tick<c.remembered.prey_until){
        const auto tile=unsigned(c.remembered.prey-1);
        if(tile<w.tiles.size()&&tile!=std::size_t(c.y)*width+c.x)
            return {int(tile%width),int(tile/width),true};
    }
#endif
    return local;
}
}
