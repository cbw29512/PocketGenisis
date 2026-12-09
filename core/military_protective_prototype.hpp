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
    probability::BasisPoints baseline{};
    std::int64_t signed_modifier{};
    production_trial::LossTable failure_loss{};
};
inline bool valid(const ProtectivePolicy& p) noexcept {
    return p.prepared&&p.binding&&p.condition&&p.baseline>=10&&p.baseline<probability::full&&
        production_trial::valid(p.failure_loss);
}
struct ProtectiveInputs {unsigned hide{},binding{};bool ready{};};
inline ProtectiveInputs plan(const hides::Store& s,unsigned tile,
        const ProtectivePolicy& p,std::uint64_t tick) noexcept {
    if(!valid(p)||!hides::valid(s,tick)||tile>=material_tools::slots||
       !s.tools.remaining[tile]||s.tools.used==UINT64_MAX||
       s.protective_attempts==UINT64_MAX||s.protective_assemblies==UINT64_MAX||
       p.prepared>UINT64_MAX-s.protective_hide||
       p.binding>UINT64_MAX-s.protective_binding||
       p.binding>UINT64_MAX-s.bindings.consumed||
       p.prepared>UINT64_MAX-s.protective_hide_scrap||
       p.binding>UINT64_MAX-s.protective_binding_scrap)return {};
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
    if(!p.ready||!reconciles_protective_subset(stock,inputs))return false;
    const auto exposure=technology_effects::signed_exposure(true,
        technology_effects::Die::d1000,policy.baseline,policy.signed_modifier);
    if(!exposure.effective_faces||exposure.effective_faces>=probability::faces||
       !replay_production(stock,w.seed)||stock.protective_history.size()>=production::limit)return false;
    production_trial::Record decision{w.tick,worker.id,council.store,
        static_cast<std::uint16_t>(exposure.effective_faces),
        static_cast<std::uint16_t>(production_trial::draw(w.seed,w.tick,worker.id,council.store))};
    const bool success=production_trial::succeeded(decision);
    if(!success)decision.loss_roll=static_cast<std::uint8_t>(
        production_trial::draw_loss(w.seed,w.tick,worker.id,council.store));
    const auto loss=success?0:policy.failure_loss[decision.loss_roll-1];
    const auto hide_scrap=production_trial::lost(policy.prepared,loss);
    const auto binding_scrap=production_trial::lost(policy.binding,loss);
    auto totals=stock.protective_trials;
    if(!production_trial::record(totals,decision))return false;
    const auto role=unsigned(career::registry::Role::material_processor);
    const auto paid=worker.career_time.ticks[career::work_time::index(role)];
    if(paid==UINT64_MAX)return false;
    production::Receipt receipt{};
    receipt.trial=decision;
    receipt.community=technology_effects::retained(knowledge,worker,discovery::sewing).community;
    receipt.asset=success?stock.produced+1:0;
    receipt.paid_before=paid;receipt.paid_after=paid+1;
    receipt.tile=static_cast<std::uint16_t>(tile);receipt.condition=policy.condition;
    receipt.planned_a=policy.prepared;receipt.planned_b=policy.binding;
    receipt.before_a=inputs.prepared[p.hide].units;receipt.before_b=inputs.bindings.lots[p.binding].units;
    receipt.after_a=static_cast<std::uint16_t>(receipt.before_a-(success?policy.prepared:hide_scrap));
    receipt.after_b=static_cast<std::uint16_t>(receipt.before_b-(success?policy.binding:binding_scrap));
    receipt.tool_before=inputs.tools.remaining[tile];receipt.tool_after=receipt.tool_before-1;
    receipt.loss=policy.failure_loss;
    if(!production::valid(receipt,w.tick,w.next_citizen_id))return false;
    // Reserve before paid work so allocation cannot silently drop evidence.
    try{stock.protective_history.reserve(stock.protective_history.size()+1);}
    catch(...){return false;}
    // True means a paid attempt committed, not necessarily a finished item.
    // Failure spends labor and tool condition; only the D10-derived
    // discarded fraction leaves inventory. The remainder stays local.
    return attempt(stock,w,council.store,worker,Kind::protective,policy.condition,eden,success,
        [&]() noexcept {
            if(!material_tools::use(inputs.tools,tile))return false;
            ++inputs.protective_attempts;
            if(success){
                debit(inputs.prepared,inputs.prepared_count,p.hide,policy.prepared);
                debit(inputs.bindings.lots,inputs.bindings.count,p.binding,policy.binding);
                ++inputs.protective_assemblies;
                inputs.protective_hide+=policy.prepared;
                inputs.protective_binding+=policy.binding;
                inputs.bindings.consumed+=policy.binding;
            }else{
                if(hide_scrap)debit(inputs.prepared,inputs.prepared_count,p.hide,hide_scrap);
                if(binding_scrap)debit(inputs.bindings.lots,inputs.bindings.count,p.binding,binding_scrap);
                inputs.protective_hide_scrap+=hide_scrap;
                inputs.protective_binding_scrap+=binding_scrap;
                inputs.bindings.consumed+=binding_scrap;
            }
            stock.last_protective=decision;
            stock.protective_trials=totals;
            stock.protective_history.push_back(receipt);
            // Publish into the same ordered stream as civilian tool work.
            // The ordinary work owner has already preflighted paid labor.
            if(clothing::runtime::sink){
                clothing::runtime::Receipt work{};
                work.tick=w.tick;work.actor=worker.id;work.community=receipt.community;
                work.made=inputs.garments_made;work.tile=tile;
                work.stone_before=work.stone_after=w.tiles[tile].stone;
                work.tool_before=receipt.tool_before;work.tool_after=receipt.tool_after;
                work.protective=true;work.production=receipt;
                clothing::runtime::sink(clothing::runtime::context,work);
            }
            return true;
        });
}
}
