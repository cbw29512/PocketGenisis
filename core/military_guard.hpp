#pragma once
#include "military_practice.hpp"
#include "military_command.hpp"

namespace genesis::military::guard {
inline constexpr unsigned version=1;
// Provisional completed-action milestones, not elapsed years or
// historically calibrated rates. Command grades require future
// independently evidenced appointments and actual roster vacancies.
inline constexpr unsigned warrior_actions=10,veteran_actions=50;
inline bool review(Citizen& soldier,std::uint64_t tick) noexcept {
    auto next=soldier;
    auto& b=next.military_service;
    const auto required=b.grade==service::Grade::recruit?warrior_actions:
        b.grade==service::Grade::warrior?veteran_actions:0;
    if(!required||b.training<required||b.duty<required)return false;
    if(!service::promote(b,tick,static_cast<service::Grade>(unsigned(b.grade)+1),
            []() noexcept{return true;})||!valid_military_service(next,tick))return false;
    const auto before_service=soldier.military_service;
    soldier.military_service=b;
    service_history::publish(tick,soldier.id,service_history::Kind::promoted,before_service,b);
    return true;
}
// A guard watches a real local reserve, not an invented military building.
// Travel consumes the shared action but does not earn a completed watch.
// Watching costs the available action and requires usable equipment and
// actual rations; it does not fabricate combat, protection or casualties.
inline bool watch(World& w,Citizen& soldier,const equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!labor::eligible(w,soldier,sanctuary)||
       is_ill(soldier)||!service::runtime_admitted(soldier.military_service)||
       !soldier.military_service.training||!land_walkable(w,soldier.x,soldier.y))return false;
    const auto slot=live_slot(w,soldier.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot])return false;
    const auto& b=soldier.military_service;
    const equipment::Asset* item=nullptr;
    for(unsigned i=0;i<stock.count&&i<stock.assets.size();++i)
        if(stock.assets[i].id==service::current_asset(b)){item=&stock.assets[i];break;}
    if(!item||item->holder!=soldier.id||item->organization!=b.organization||
       item->kind!=equipment::Kind::basic||!item->producer||!item->production_community||
       item->condition<=1||item->changed_tick>=w.tick)return false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store!=b.organization||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        if(term.organization!=b.organization||!mandate::for_term(farms,term)||
           polity::membership(w,sites,farms,homes,soldier).polity!=b.organization)return false;
        const auto& station=sites.sites[construction::store_slot(i)];
        if(station.stage!=construction::Stage::complete||station.started!=term.organization||
           station.tile>=w.tiles.size()||!land_walkable(w,station.tile%width,station.tile/width)||
           (sanctuary&&founder_policy::contains(*sanctuary,station.tile%width,station.tile/width)))return false;
        if(workplace_responsibility::distance(soldier,station)>1){
            auto probe=soldier;
            if(!move_toward(w,probe,station.tile%width,station.tile/width)||
               (sanctuary&&founder_policy::contains(*sanctuary,probe.x,probe.y)))return false;
            soldier.x=probe.x;soldier.y=probe.y;soldier.action=probe.action;
            project_labor::used(w,soldier.id);
            return true;
        }
        if(!labor::credit(w,soldier,false,sanctuary,[&]() noexcept {
            return workplace_responsibility::distance(soldier,station)<=1;
        }))return false;
        // Review only after actual credited duty under current authority.
        if(!review(soldier,w.tick))
            (void)command::review(w,soldier,stock,knowledge,sites,farms,homes,sanctuary);
        return true;
    }
    return false;
}
inline bool advance(World& w,const equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!stock.count||stock.count>stock.assets.size())return false;
    const unsigned start=unsigned(w.tick%stock.count);
    for(unsigned n=0;n<stock.count;++n){
        const auto& a=stock.assets[(start+n)%stock.count];
        if(!a.holder||a.kind!=equipment::Kind::basic||a.condition<=1)continue;
        const auto slot=live_slot(w,a.holder);
        if(slot>=2&&slot<live_capacity&&slot-2<w.descendant_count&&
           watch(w,w.descendants[slot-2],stock,knowledge,sites,farms,homes,sanctuary))return true;
    }
    return false;
}
// One world service action per tick; alternate priority so a single
// soldier can train and serve. No new random stream or per-tick roster.
inline bool schedule(World& w,equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto train=[&]() noexcept {
        return practice::advance(w,stock,knowledge,sites,farms,homes,sanctuary);
    };
    const auto duty=[&]() noexcept {
        return advance(w,stock,knowledge,sites,farms,homes,sanctuary);
    };
    return w.tick%2?(duty()||train()):(train()||duty());
}
}
