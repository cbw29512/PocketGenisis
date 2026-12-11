#pragma once
#include "military_admission.hpp"

namespace genesis::military::practice {
inline constexpr unsigned version=2;
// Provisional physical practice cost, one existing condition unit per
// credited action. Do not destroy the last usable unit until replacement
// or discharge has a canonical transaction. No new experience ledger.
// Separate deterministic personal decision domain; never advance the
// shared world RNG. Current inclination and health are provisional
// willingness/readiness weights, not a historical training probability.
inline bool willing(const World& w,const Citizen& soldier) noexcept {
    if(soldier.combat_inclination>100||soldier.health>100)return false;
    const unsigned threshold=1u+(98u*unsigned(soldier.combat_inclination)*
        unsigned(soldier.health))/10000u;
    auto identity=capability::individual(w.seed,soldier.id,UINT64_C(0x4D494C5052414331));
    Rng decision{identity.next()^w.tick};
    std::uint32_t roll{};
    return decision.bounded(decision_probability::faces,roll)&&
        probability::succeeds_on<decision_probability::faces>(roll,threshold);
}
inline bool train(World& w,Citizen& soldier,equipment::Book& stock,
        const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!labor::eligible(w,soldier,sanctuary)||
       !service::runtime_admitted(soldier.military_service)||is_ill(soldier))return false;
    const auto& book=soldier.military_service;
    const auto* item=equipment::find(stock,service::current_asset(book));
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
        authorized=term.organization==book.organization&&mandate::for_term(farms,term)&&
            polity::membership(w,sites,farms,homes,soldier).polity==book.organization;
        break;
    }
    if(!authorized||!willing(w,soldier))return false;
    return labor::credit(w,soldier,true,sanctuary,[&]() noexcept {
        return equipment::wear(stock,w,service::current_asset(book),soldier,1);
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
    const unsigned start=unsigned(w.tick%stock.count);
    for(unsigned n=0;n<stock.count;++n){
        const auto& item=stock.assets[(start+n)%stock.count];
        if(!item.holder||item.kind!=equipment::Kind::basic||item.condition<=1)continue;
        const auto slot=live_slot(w,item.holder);
        if(slot>=2&&slot<live_capacity&&slot-2<w.descendant_count&&
           train(w,w.descendants[slot-2],stock,knowledge,sites,farms,homes,sanctuary))
            return true;
    }
    return false;
}
}
