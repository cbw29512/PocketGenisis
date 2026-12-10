#pragma once
#include "military_labor.hpp"
#include "clothing_runtime.hpp"
#include "material_tool_custody_validation.hpp"

namespace genesis::military::production {
// A real abstract production transaction; no physical fabrication recipe.
// Reuse the existing civilian assembly unit accounting and tool wear.
// New-item condition uses the existing normalized inventory scale.
// Scheduling belongs to the separate late procurement adapter.
// No benefit multiplier or military admission.
inline constexpr unsigned version=2;
struct Receipt {
    std::uint64_t tick{},actor{},community{},organization{},asset{},manufactured{};
    unsigned tile{},prepared_before{},binding_before{},tool_before{},tool_after{};
    equipment::Kind kind{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
// Only the registered abstract equipment classes are admitted.
inline technology_effects::Retained capability(const discovery::State& k,const Citizen& c,
        equipment::Kind kind) noexcept {
    if(kind!=equipment::Kind::basic&&kind!=equipment::Kind::protective)return {};
    const auto target=kind==equipment::Kind::basic?discovery::military_equipment:discovery::protective_armor;
    const auto retained=technology_effects::retained(k,c,target);
    if(!retained.community||!retained.level)return {};
    const auto known=[&](discovery::Tech tech) noexcept {
        const auto level=technology_effects::retained(k,c,tech);
        return discovery::actor_knows(k,c,tech)&&level.level&&level.community==retained.community;
    };
    if(!known(target)||!known(discovery::stone_tools)||!known(discovery::cordage))return {};
    if(kind==equipment::Kind::basic){if(!known(discovery::hafting))return {};}
    else if(!known(discovery::hide_processing)||!known(discovery::sewing))return {};
    return retained;
}
inline bool commit(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,hides::Store& materials,equipment::Book& gear,
        const Citizen& chair,Citizen& worker,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary,Receipt& result,
        equipment::Kind kind=equipment::Kind::protective) noexcept {
    result={};
    if(!w.tick||!project_labor::active||!founder_policy::may_work(worker,w.tick)||
       live_citizen(w,worker.id)!=&worker||worker.x>=width||worker.y>=height||
       !discovery::available(worker)||is_ill(worker)||project_labor::blocked(w,worker.id)||
       construction::project_for(sites,worker.id)>=0||
       discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||
       (sanctuary&&(!founder_policy::valid(*sanctuary)||
        founder_policy::contains(*sanctuary,worker.x,worker.y)))||
       !hides::valid(materials,w.tick)||
       !material_tools::custodians_match_world(materials.tools,w)||
       !equipment::valid(w,gear)||
       gear.manufactured!=materials.equipment_made||gear.manufactured==UINT64_MAX||
       gear.received==UINT64_MAX||gear.count==gear.assets.size())return false;
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
        chair,organization,sanctuary);
    if(!term.organization||!mandate::for_term(farms,term)||
       polity::membership(w,sites,farms,homes,worker).polity!=organization)return false;
    const auto retained=capability(knowledge,worker,kind);
    if(!retained.community||!retained.level)return false;
    // Both output classes use one provisional abstract assembly unit.
    // This is not a literal recipe or measured historical cost.
    const auto tile=unsigned(worker.y)*width+worker.x;
    const auto inputs=clothing::runtime::plan(materials,tile,w.tiles[tile].stone);
    if(!inputs.ready||!materials.tools.remaining[tile])return false;
    const auto prepared=materials.prepared[inputs.hide].units;
    const auto binding=materials.bindings.lots[inputs.binding].units;
    const auto tool=materials.tools.remaining[tile];
    const auto asset=gear.received+1;
    // The existing paid-task owner reserves accident evidence and credits
    // only a successful transaction. The inventory receiver validates all
    // capacity and identity constraints before consuming actual materials.
    if(!career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick,[&]() noexcept {
            if(!equipment::receive(gear,w,asset,organization,tile,kind,
                    100,[&]() noexcept {
                        return clothing::runtime::consume_assembly(materials,tile,inputs);
                    }))return false;
            auto& made=gear.assets[gear.count-1];
            made.producer=worker.id;made.production_community=retained.community;
            ++gear.manufactured;++materials.equipment_made;
            worker.action=Action::process_material;
            return true;
        }))return false;
    project_labor::used(w,worker.id);
    result={w.tick,worker.id,retained.community,organization,asset,gear.manufactured,
            tile,prepared,binding,tool,materials.tools.remaining[tile],kind};
    if(sink)sink(context,result);
    return true;
}
}
