#pragma once
#include "military_labor.hpp"
#include "clothing_runtime.hpp"

namespace genesis::military::production {
// A real abstract production transaction; no physical fabrication recipe.
// Reuse the existing civilian assembly unit accounting and tool wear.
// New-item condition uses the existing normalized inventory scale.
// Scheduling belongs to the separate late procurement adapter.
// No benefit multiplier or military admission.
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},actor{},community{},organization{},asset{},manufactured{};
    unsigned tile{},prepared_before{},binding_before{},tool_before{},tool_after{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool commit(World& w,const discovery::State& knowledge,
        const construction::State& sites,const multi_field::State& farms,
        const housing::State& homes,hides::Store& materials,equipment::Book& gear,
        const Citizen& chair,Citizen& worker,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary,Receipt& result) noexcept {
    result={};
    if(!w.tick||!project_labor::active||!founder_policy::may_work(worker,w.tick)||
       live_citizen(w,worker.id)!=&worker||worker.x>=width||worker.y>=height||
       !discovery::available(worker)||is_ill(worker)||project_labor::blocked(w,worker.id)||
       construction::project_for(sites,worker.id)>=0||
       discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||
       (sanctuary&&(!founder_policy::valid(*sanctuary)||
        founder_policy::contains(*sanctuary,worker.x,worker.y)))||
       !hides::valid(materials,w.tick)||!equipment::valid(w,gear)||
       gear.manufactured!=materials.equipment_made||gear.manufactured==UINT64_MAX||
       gear.received==UINT64_MAX||gear.count==gear.assets.size())return false;
    const auto term=polity::authority_term(w,knowledge,sites,farms,homes,
        chair,organization,sanctuary);
    if(!term.organization||!mandate::for_term(farms,term)||
       polity::membership(w,sites,farms,homes,worker).polity!=organization)return false;
    const auto retained=technology_effects::retained(knowledge,worker,discovery::protective_armor);
    if(!retained.community||!retained.level)return false;
    // Enforce the real transitive catalog prerequisites, not only the
    // latest discovery flag. Foreign or lost capability cannot produce.
    for(const auto tech:{discovery::stone_tools,discovery::cordage,discovery::hide_processing,
                         discovery::sewing,discovery::protective_armor}){
        const auto local=technology_effects::retained(knowledge,worker,tech);
        if(!discovery::actor_knows(knowledge,worker,tech)||!local.level||
           local.community!=retained.community)return false;
    }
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
            if(!equipment::receive(gear,w,asset,organization,tile,equipment::Kind::protective,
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
            tile,prepared,binding,tool,materials.tools.remaining[tile]};
    if(sink)sink(context,result);
    return true;
}
}
