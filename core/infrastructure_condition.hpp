#pragma once
#include "construction.hpp"
#ifdef PG_BUILDING_UPKEEP_PROBE
#include "population.hpp"
#endif

namespace genesis::infrastructure {
// Shared candidate for physical condition. No new simulation tick or RNG.
// Parameters are provisional; no change to the existing save schema.
inline constexpr unsigned maximum_condition=100,repair_points=10;
inline constexpr std::uint64_t wear_interval=ticks_per_year/12;
struct Condition {
    unsigned remaining{};
    std::uint64_t completion{},last_wear{},last_repair{},wear{},restored{},wood{},stone{};
};
inline bool valid(const Condition& c) noexcept {
    if(!c.completion)return !c.remaining&&!c.last_wear&&!c.last_repair&&!c.wear&&!c.restored&&!c.wood&&!c.stone;
    if(c.remaining>maximum_condition||c.last_wear<c.completion||
       (c.last_repair&&c.last_repair<c.completion)||c.wood!=c.stone||
       c.wood>c.restored||c.restored/repair_points+unsigned(c.restored%repair_points!=0)>c.wood||
       c.wear<c.restored)return false;
    return c.wear-c.restored==maximum_condition-c.remaining;
}
inline bool initialize(Condition& c,const construction::Site& site) noexcept {
    if(!valid(c)||c.completion||site.stage!=construction::Stage::complete||!site.finished)return false;
    c.remaining=maximum_condition;c.completion=site.finished;c.last_wear=site.finished;
    return true;
}
inline bool matches(const Condition& c,const construction::Site& site) noexcept {
    return valid(c)&&c.completion&&site.stage==construction::Stage::complete&&site.finished==c.completion;
}
inline unsigned capacity(const Condition& c,unsigned nominal) noexcept {
    if(!valid(c)||!c.completion)return 0;
    return static_cast<unsigned>(std::uint64_t(nominal)*c.remaining/maximum_condition);
}
// Age-based deterioration; a delayed call applies elapsed periods, capped
// by remaining fabric. No loss is invented after the structure is ruined.
// External physical damage uses the same conserved condition ledger as
// ordinary wear, but never advances the age clock or credits a repair.
inline bool damage(Condition& c,const construction::Site& site,unsigned points) noexcept {
    if(!matches(c,site)||points>c.remaining||points>UINT64_MAX-c.wear)return false;
    c.remaining-=points;c.wear+=points;return true;
}
inline bool age(Condition& c,const construction::Site& site,std::uint64_t now) noexcept {
    if(!matches(c,site)||now<c.last_wear)return false;
    const auto periods=(now-c.last_wear)/wear_interval;
    const auto lost=std::min<std::uint64_t>(periods,c.remaining);
    if(lost>std::numeric_limits<std::uint64_t>::max()-c.wear)return false;
    c.remaining-=static_cast<unsigned>(lost);c.wear+=lost;
    c.last_wear+=periods*wear_interval;
    return true;
}
inline bool qualified_repairer(const World& w,const discovery::State& knowledge,
                                const Citizen& worker,unsigned slot) noexcept {
    if(slot>=construction::site_count||!worker.id)return false;
#ifdef PG_D1000_RESEARCH_PROBE
    if(!founder_policy::is_mortal(worker.id)||
       !discovery::actor_knows(knowledge,worker,construction::blueprints[construction::kind_at(slot)].knowledge))
        return false;
#else
    if(worker.id<=2)return &worker==&w.founders[worker.id-1]&&
        (knowledge.known[worker.id-1]&discovery::tech_bit(construction::blueprints[construction::kind_at(slot)].knowledge));
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
#ifdef PG_D1000_RESEARCH_PROBE
    return construction::kind_at(slot)==construction::hut&&
           life_stage(worker,w.tick)>=LifeStage::adult&&live_citizen(w,worker.id)==&worker;
#else
    return construction::kind_at(slot)==construction::hut&&worker.maintenance_learned&&
           life_stage(worker,w.tick)>=LifeStage::adult&&live_citizen(w,worker.id)==&worker;
#endif
#else
    return false;
#endif
}
// Read-only actual repair preflight. Remote offers additionally require
// a reachable movement step; only the commit requires same-tile presence.
inline bool repair_possible(const World& w,const discovery::State& knowledge,
        const construction::State& sites,unsigned slot,const Citizen& worker,
        const Condition& c,std::uint64_t tick,bool local) noexcept {
    if(!qualified_repairer(w,knowledge,worker,slot))return false;
    const auto& site=sites.sites[slot];
    if(site.tile>=w.tiles.size()||!matches(c,site)||!c.remaining||c.remaining==maximum_condition||
       tick<=c.last_repair||tick<c.last_wear||tick-c.last_wear>=wear_interval||
       worker.x>=width||worker.y>=height||(local&&construction::location(worker)!=site.tile)||
       !discovery::available(worker))return false;
    const auto& stock=w.tiles[site.tile];
    const auto amount=std::min(repair_points,maximum_condition-c.remaining);
    return stock.wood&&stock.stone&&c.restored<=UINT64_MAX-amount&&c.wood!=UINT64_MAX;
}
// Caller must reserve a discretionary work action before invoking repair.
// Same-tile worker, learned blueprint, genuine materials and no duplicate
// repair of this building on the same tick. No automatic reconstruction.
inline bool repair(World& w,const discovery::State& knowledge,const construction::State& sites,
                   unsigned slot,Citizen& worker,Condition& c
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                   ,std::uint64_t service_tick=0
#endif
                   ) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(service_tick&&(w.tick==UINT64_MAX||service_tick!=w.tick+1))return false;
    const auto tick=service_tick?service_tick:w.tick;
#else
    const auto tick=w.tick;
#endif
    if(!repair_possible(w,knowledge,sites,slot,worker,c,tick,true))return false;
    auto& stock=w.tiles[sites.sites[slot].tile];
    const auto amount=std::min(repair_points,maximum_condition-c.remaining);
    --stock.wood;--stock.stone;++c.wood;++c.stone;
    c.remaining+=amount;c.restored+=amount;c.last_repair=tick;
    return true;
}
}
