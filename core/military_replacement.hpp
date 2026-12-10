#pragma once
#include "military_admission.hpp"

namespace genesis::military::replacement {
// Replacement is a physical transaction, not another enlistment or
// a rewrite of the original consent receipt. No extra training credit.
inline bool exchange(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,const hides::Store& materials,
        Citizen& soldier,std::uint64_t asset,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!labor::eligible(w,soldier,sanctuary)||is_ill(soldier)||
       !admission::valid_custody(w,stock)||!hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       stock.manufactured!=materials.equipment_made)return false;
    const auto slot=live_slot(w,soldier.id);
    if(slot<2||slot>=live_capacity||project_labor::active->reserved[slot]||
       project_labor::active->used[slot])return false;
    const auto& book=soldier.military_service;
    bool authorized=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store!=book.organization||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        authorized=term.organization==book.organization&&mandate::for_term(farms,term)&&
            polity::membership(w,sites,farms,homes,soldier).polity==book.organization;
        break;
    }
    if(!authorized)return false;
    const auto* old=equipment::find(stock,service::current_asset(book));
    auto* fresh=equipment::find(stock,asset);
    if(!old||old->holder!=soldier.id||old->condition!=1||old->changed_tick>=w.tick||
       !fresh||fresh->holder||fresh->kind!=equipment::Kind::basic||
       fresh->organization!=book.organization||!fresh->producer||!fresh->production_community||
       fresh->condition<=1||fresh->changed_tick>=w.tick||
       fresh->tile!=unsigned(soldier.y)*width+soldier.x)return false;
    auto staged=soldier;
    staged.military_service.replacement_asset=asset;
    staged.military_service.replacement_tick=w.tick;
    if(!valid_military_service(staged,w.tick))return false;
    // Preflight all failure paths before spending the final worn unit.
    // Retire through existing owner, then find the still-live new asset
    // after sorted compaction. All checked properties of fresh survive.
    if(!equipment::wear(stock,w,old->id,soldier,1))return false;
    fresh=equipment::find(stock,asset);
    fresh->holder=soldier.id;fresh->tile=equipment::carried_tile;fresh->changed_tick=w.tick;
    const auto before_service=soldier.military_service;
    soldier.military_service=staged.military_service;
    service_history::publish(w.tick,soldier.id,service_history::Kind::replaced,
        before_service,soldier.military_service);
    project_labor::used(w,soldier.id);
    return true;
}
inline bool advance(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,equipment::Book& stock,const hides::Store& materials,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!stock.count||stock.count>stock.assets.size())return false;
    for(unsigned i=0;i<stock.count;++i){
        const auto& old=stock.assets[i];
        if(!old.holder||old.kind!=equipment::Kind::basic||old.condition!=1||
           old.changed_tick>=w.tick)continue;
        const auto slot=live_slot(w,old.holder);
        if(slot<2||slot>=live_capacity||slot-2>=w.descendant_count)continue;
        auto& soldier=w.descendants[slot-2];
        for(unsigned j=0;j<stock.count;++j){
            const auto& a=stock.assets[j];
            if(!a.holder&&a.kind==equipment::Kind::basic&&a.condition>1&&
               a.organization==old.organization&&a.changed_tick<w.tick&&
               a.tile==unsigned(soldier.y)*width+soldier.x&&
               exchange(w,knowledge,sites,farms,homes,stock,materials,soldier,a.id,sanctuary))
                return true;
        }
    }
    return false;
}
}
