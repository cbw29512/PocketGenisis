#pragma once
#if !defined(PG_D1000_RESEARCH_PROBE) || !defined(PG_STONE_TOOL_BENEFIT_PROBE) || !defined(PG_SHELTER_CONDITION_PROBE) || !defined(PG_BUILDING_UPKEEP_PROBE) || !defined(PG_HOUSING_OCCUPANCY_PROBE) || !defined(PG_RESERVE_GOAL_PROBE) || !defined(PG_FOOD_BATCH_PROBE) || !defined(PG_FOOD_DRYING_PROBE)
#error "Infrastructure codec requires current full laboratory layout"
#endif
#include "../core/integrated_world.hpp"
#include "byte_codec.hpp"

namespace genesis::storage::lab_infrastructure {
struct Snapshot {
    construction::State sites{};
    storage::State reserve{};
    cooking::State cooked{};
    shelter::State sheltered{};
    infrastructure::Shelters shelter_conditions{};
    infrastructure::Upkeep upkeep{};
    settlement::State home{};
    housing::State residences{};
};
// Fixed-width wire fields; never dump C++ structs or compiler padding.
inline void boolean(Writer& io,bool v){io.field(static_cast<std::uint8_t>(v));}
inline void boolean(Reader& io,bool& v){
    std::uint8_t n{};io.field(n);
    if(n>1)throw std::runtime_error("invalid infrastructure boolean");
    v=n!=0;
}
template<class IO,class T> inline void tool_fields(IO& io,T& t){
    io.field(t.remaining);io.field(t.crafted);io.field(t.assisted);
}
template<class IO,class S> inline void fields(IO& io,S& s){
    for(auto& site:s.sites.sites){
        io.field(site.stage);io.field(site.tile);io.field(site.owner);io.field(site.work);
        io.field(site.started);io.field(site.finished);io.field(site.last_work);
        io.field(site.builder);tool_fields(io,site.implement);
    }
    for(auto& t:s.sites.implements)tool_fields(io,t);
    io.field(s.sites.pending_builder);io.field(s.sites.pending_slot);
    for(unsigned i=0;i<construction::store_count;++i){
        auto& f=storage::local_state(s.reserve,i);
        io.field(f.balance);io.field(f.target);boolean(io,f.refilling);
    io.field(f.deposited);io.field(f.withdrawn);io.field(f.spoiled);io.field(f.assisted);
    io.field(f.lots.count);for(auto& e:f.lots.expiry)io.field(e);
        io.field(f.drying_ready);io.field(f.dried);io.field(f.drying_fuel);io.field(f.drying_failed);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        io.field(f.drying_expiry);
        for(auto& n:f.seasonal.observed)io.field(n);
        for(auto& n:f.seasonal.food)io.field(n);
#endif
    }
    io.field(s.cooked.meals);io.field(s.cooked.wood);io.field(s.cooked.relief);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    io.field(s.cooked.extra_relief);io.field(s.cooked.benefit_credit);
#endif
    io.field(s.sheltered.extra_recovery);
    for(auto& c:s.shelter_conditions){
        io.field(c.remaining);io.field(c.completion);io.field(c.last_wear);
        io.field(c.last_repair);io.field(c.wear);io.field(c.restored);io.field(c.wood);io.field(c.stone);
    }
    for(auto& id:s.upkeep.last_worker)io.field(id);
    for(auto& role:s.upkeep.roles){
        io.field(role.manager);io.field(role.since);io.field(role.last_near);
        io.field(role.assignments);io.field(role.vacancies);
    }
    io.field(s.home.steps);io.field(s.home.arrivals);
    for(auto& hut:s.residences.beds)for(auto& bed:hut){
        io.field(bed.id);io.field(bed.since);io.field(bed.last_near);
    }
    io.field(s.residences.admitted);io.field(s.residences.departed);
}
}
