#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Controlled equipment scheduling requires the unified lab profile"
#endif
#include "military_protective_prototype.hpp"
#include "military_equipment_custody.hpp"

namespace genesis::military::manufacturing {
// Explicit controlled-lab policy, not a qualified technology. The
// canonical integrated entry point does not supply one.
struct Policy {
    std::uint64_t interval{};
    equipment::ProtectivePolicy protection{};
};
inline bool valid(const Policy& p) noexcept {
    return p.interval&&equipment::valid(p.protection);
}
struct Demand {unsigned missing{},unassigned{};};
inline Demand demand(const equipment::Stock& stock,std::uint64_t organization) noexcept {
    Demand result{};
    if(!organization||stock.count>equipment::capacity)return result;
    for(unsigned i=0;i<stock.count;++i){
        const auto& a=stock.assets[i];
        if(a.organization!=organization)continue;
        if(a.kind==equipment::Kind::protective&&!a.holder)++result.unassigned;
        if(a.kind==equipment::Kind::primitive&&a.holder&&
           !equipment::has_kind(stock,a.holder,equipment::Kind::protective))++result.missing;
    }
    return result;
}
// Production follows ordinary material work, preserving civilian
// reservations. Limit to one paid attempt per actual office per due
// tick, and never manufacture beyond the real outstanding demand.
template<class Farms>
inline unsigned schedule(equipment::Stock& stock,hides::Store& inputs,World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,const Policy* policy,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!policy||!valid(*policy)||!w.tick||w.tick%policy->interval||
       !project_labor::active||!eden||!founder_policy::valid(*eden)||
       !stock.count||!equipment::valid_custody(stock,w)||
       !equipment::reconciles_protective_subset(stock,inputs))return 0;
    unsigned attempts=0;
    const auto members=polity::census(w,sites,farms,homes);
    for(unsigned office=0;office<construction::store_count;++office){
        const auto& council=food_council::at(farms,office);
        const auto* chair=live_citizen(w,council.chair);
        if(!chair||!mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden))continue;
        const auto needed=demand(stock,council.store);
        if(needed.missing<=needed.unassigned)continue;
        for(const auto& member:members){
            if(!member.id||member.id==council.chair||member.affiliation.polity!=council.store||
               member.affiliation.source!=polity::Source::residence)continue;
            const auto slot=live_slot(w,member.id);
            if(slot<2||slot>=live_capacity)continue;
            auto& worker=w.descendants[slot-2];
            if(worker.career_time.occupation||worker.action!=Action::idle||
               project_labor::blocked(w,worker.id)||worker.hunger>=12||worker.thirst>=12)continue;
            if(equipment::protective_prototype(stock,inputs,w,knowledge,sites,farms,homes,
                                      worker,office,eden,policy->protection)){
                ++attempts;break;
            }
        }
    }
    return attempts;
}
// Issue only real unassigned stock to a locally present active member.
// Use the same shared action reservation, never grant free duty or
// duplicate equipment. No transport or acquisition by implication.
template<class Farms>
inline unsigned issue(equipment::Stock& stock,World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!project_labor::active||!eden||!founder_policy::valid(*eden)||
       !stock.count||!equipment::valid_custody(stock,w))return 0;
    unsigned issued=0;
    for(unsigned i=0;i<stock.count;++i){
        const auto a=stock.assets[i];
        if(a.kind!=equipment::Kind::protective||a.holder)continue;
        unsigned office=0;
        for(;office<construction::store_count;++office)
            if(food_council::at(farms,office).store==a.organization)break;
        if(office==construction::store_count)continue;
        for(unsigned j=0;j<stock.count;++j){
            const auto& base=stock.assets[j];
            if(base.kind!=equipment::Kind::primitive||base.organization!=a.organization||!base.holder)continue;
            const auto slot=live_slot(w,base.holder);
            if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
               project_labor::active->used[slot])continue;
            auto& person=w.descendants[slot-2];
            if(!labor::eligible(w,person,eden)||person.x>=width||person.y>=height||
               unsigned(person.y)*width+person.x!=a.tile)continue;
            if(equipment::issue(stock,w,knowledge,sites,farms,homes,person,office,a.id,eden)){
                project_labor::used(w,person.id);++issued;break;
            }
        }
    }
    return issued;
}
}
