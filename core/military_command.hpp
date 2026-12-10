#pragma once
#include "military_readiness.hpp"

namespace genesis::military::command {
inline constexpr unsigned version=1;
// Initial bounded local supervisory role. Five ready soldiers is a
// provisional staffing threshold, not a historical army-size claim.
// One band appointment per actual polity; no higher fictional formations.
inline constexpr unsigned band_minimum=5,review_interval=50;
inline bool vacancy(const readiness::Snapshot& roster) noexcept {
    return roster.valid&&roster.ready>=band_minimum&&!roster.appointed;
}
inline bool review(World& w,Citizen& soldier,const equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto& b=soldier.military_service;
    // Review only after completed service milestones, not elapsed time.
    if(live_citizen(w,soldier.id)!=&soldier||
       b.status!=service::Status::active||b.command_since||b.last_action!=w.tick||
       b.duty<review_interval||b.duty%review_interval||
       b.training<review_interval||
       (b.grade!=service::Grade::veteran&&b.grade!=service::Grade::band_leader)||
       !effective_score(soldier,soldier.intelligence,w.tick,Capability::intelligence)||
       !effective_score(soldier,soldier.perception,w.tick,Capability::perception))return false;
    bool authorized=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store!=b.organization||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        authorized=term.organization==b.organization&&mandate::for_term(farms,term);
        break;
    }
    if(!authorized)return false;
    const auto roster=readiness::capture(w,knowledge,sites,farms,homes,
        stock,b.organization,sanctuary,soldier.id);
    if(!vacancy(roster)||!roster.requested_ready)return false;
    auto staged=soldier;auto& next=staged.military_service;
    if(next.grade==service::Grade::veteran&&
       !service::promote(next,w.tick,service::Grade::band_leader,
                        []() noexcept{return true;}))return false;
    next.command_since=w.tick;
    if(!valid_military_service(staged,w.tick))return false;
    const auto before_service=soldier.military_service;
    soldier.military_service=next;
    if(before_service.grade!=next.grade)
        service_history::publish(w.tick,soldier.id,service_history::Kind::promoted,before_service,next);
    service_history::publish(w.tick,soldier.id,service_history::Kind::appointed,before_service,next);
    return true;
}
// Reconcile persisted appointments on annual institutional review.
// Loss of a supported roster removes the assignment, not earned grade.
inline void reconcile(World& w,const equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||w.tick%ticks_per_year)return;
    for(unsigned i=0;i<stock.count&&i<stock.assets.size();++i){
        const auto& a=stock.assets[i];if(!a.holder)continue;
        const auto slot=live_slot(w,a.holder);
        if(slot<2||slot>=live_capacity||slot-2>=w.descendant_count)continue;
        auto& person=w.descendants[slot-2];auto& b=person.military_service;
        if(!b.command_since)continue;
        bool authorized=false;
        for(unsigned j=0;j<construction::store_count;++j){
            const auto& office=food_council::at(farms,j);
            if(office.store!=b.organization||!office.chair)continue;
            const auto* chair=live_citizen(w,office.chair);
            if(!chair)continue;
            const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
                *chair,office.store,sanctuary);
            authorized=term.organization==b.organization&&mandate::for_term(farms,term);
            break;
        }
        const auto roster=readiness::capture(w,knowledge,sites,farms,homes,stock,
            b.organization,sanctuary,person.id);
        if(!authorized||!roster.valid||!roster.requested_ready||
           roster.ready<band_minimum||roster.appointed!=1){
            const auto before_service=b;b.command_since=0;
            service_history::publish(w.tick,person.id,service_history::Kind::revoked,before_service,b);
        }
    }
}
}
