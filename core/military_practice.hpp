#pragma once
#include "military_admission.hpp"

namespace genesis::military::practice {
// Provisional physical practice cost, one existing condition unit per
// credited action. Do not destroy the last usable unit until replacement
// or discharge has a canonical transaction. No new experience ledger.
inline bool train(World& w,Citizen& soldier,equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!labor::eligible(w,soldier,sanctuary)||
       !service::runtime_admitted(soldier.military_service)||is_ill(soldier))return false;
    const auto& book=soldier.military_service;
    const auto* item=equipment::find(stock,book.admission.asset);
    if(!item||item->holder!=soldier.id||item->organization!=book.organization||
       item->kind!=equipment::Kind::basic||!item->producer||!item->production_community||
       item->condition<=1||item->changed_tick>=w.tick)return false;
    // A current legitimate office and local membership are required,
    // rather than treating historical enlistment as perpetual authority.
    bool authorized=false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& office=food_council::at(farms,i);
        if(office.store!=book.organization||!office.chair)continue;
        const auto* chair=live_citizen(w,office.chair);
        if(!chair)continue;
        const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
            *chair,office.store,sanctuary);
        authorized=term.organization==book.organization&&
            polity::membership(w,sites,farms,homes,soldier).polity==book.organization;
        break;
    }
    if(!authorized)return false;
    return labor::credit(w,soldier,true,sanctuary,[&]() noexcept {
        return equipment::wear(stock,w,book.admission.asset,soldier,1);
    });
}
// Bounded initial practice scheduler. Use the existing shared action
// budget, and avoid a population scan when there are no issued items.
// This is actual practice, not random promotion or a guard-duty claim.
inline bool advance(World& w,equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!project_labor::active||!stock.count||stock.count>stock.assets.size())return false;
    for(unsigned i=0;i<stock.count;++i){
        const auto& item=stock.assets[i];
        if(!item.holder||item.kind!=equipment::Kind::basic||item.condition<=1)continue;
        auto* soldier=live_citizen(w,item.holder);
        if(soldier&&train(w,*soldier,stock,knowledge,sites,farms,homes,sanctuary))
            return true;
    }
    return false;
}
}
