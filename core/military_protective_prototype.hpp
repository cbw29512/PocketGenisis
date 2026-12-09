#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Protective equipment prototype belongs to unified lab profile"
#endif
#include "military_equipment_stock.hpp"
#include "military_authority.hpp"
#include "material_handoff.hpp"
#include "technology_effects.hpp"

namespace genesis::military::equipment {
// Abstract game inventory units only; no default manufacturing policy.
// This controlled transaction is not yet a qualified discovery or scheduler.
struct ProtectivePolicy {
    std::uint16_t prepared{},binding{},condition{};
};
inline bool valid(const ProtectivePolicy& p) noexcept {
    return p.prepared&&p.binding&&p.condition;
}
struct ProtectiveInputs {unsigned hide{},binding{};bool ready{};};
inline ProtectiveInputs plan(const hides::Store& s,unsigned tile,
        const ProtectivePolicy& p,std::uint64_t tick) noexcept {
    if(!valid(p)||!hides::valid(s,tick)||tile>=material_tools::slots||
       !s.tools.remaining[tile]||s.tools.used==UINT64_MAX||
       s.protective_assemblies==UINT64_MAX||
       p.prepared>UINT64_MAX-s.protective_hide||
       p.binding>UINT64_MAX-s.protective_binding||
       p.binding>UINT64_MAX-s.bindings.consumed)return {};
    const auto h=material_handoff::index(s.prepared,s.prepared_count,tile);
    const auto b=material_handoff::index(s.bindings.lots,s.bindings.count,tile);
    return {h,b,h<s.prepared_count&&s.prepared[h].tile==tile&&s.prepared[h].units>=p.prepared&&
        b<s.bindings.count&&s.bindings.lots[b].tile==tile&&s.bindings.lots[b].units>=p.binding};
}
template<class Lots>
inline void debit(Lots& lots,std::uint16_t& count,unsigned index,unsigned units) noexcept {
    // Preflight established the complete local quantity. Reuse the
    // existing stock removal primitive for the final unit.
    lots[index].units-=static_cast<std::uint16_t>(units-1);
    clothing::runtime::take(lots,count,index);
}
template<class Farms>
inline bool protective_prototype(Stock& stock,hides::Store& inputs,World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,Citizen& worker,
        unsigned office,const founder_policy::Sanctuary* eden,
        const ProtectivePolicy& policy) noexcept {
    if(office>=construction::store_count||!valid(policy)||!eden||
       !founder_policy::valid(*eden)||worker.x>=width||worker.y>=height||
       !discovery::available(worker)||is_ill(worker)||
       discovery::is_researcher(knowledge,worker.id))return false;
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    if(!chair||!mandate::authorized(w,knowledge,sites,farms,homes,*chair,office,eden)||
       polity::membership(w,sites,farms,homes,worker).polity!=council.store||
       !food_council::near(worker,sites.sites[construction::store_slot(office)]))return false;
    // Only existing prerequisites are checked here: the separate protective
    // capability has no runtime discovery rule yet and cannot be admitted.
    for(auto tech:{discovery::stone_tools,discovery::hide_processing,
                   discovery::cordage,discovery::sewing})
        if(!discovery::actor_knows(knowledge,worker,tech)||
           !technology_effects::retained(knowledge,worker,tech).level)return false;
    const unsigned tile=unsigned(worker.y)*width+worker.x;
    const auto p=plan(inputs,tile,policy,w.tick);
    if(!p.ready)return false;
    return complete(stock,w,council.store,worker,Kind::protective,policy.condition,eden,
        [&]() noexcept {
            if(!material_tools::use(inputs.tools,tile))return false;
            debit(inputs.prepared,inputs.prepared_count,p.hide,policy.prepared);
            debit(inputs.bindings.lots,inputs.bindings.count,p.binding,policy.binding);
            ++inputs.protective_assemblies;
            inputs.protective_hide+=policy.prepared;
            inputs.protective_binding+=policy.binding;
            inputs.bindings.consumed+=policy.binding;
            return true;
        });
}
}
