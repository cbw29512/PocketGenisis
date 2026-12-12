#pragma once
#include "hide_work_runtime.hpp"
#include "wildlife.hpp"

namespace genesis::cordage::runtime {
struct Receipt {std::uint64_t tick{},actor{},community{},produced{};unsigned tile{},before{},after{},required{},supplied{};};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool eligible(const World& w,const discovery::State& knowledge,const Citizen& worker,
                     const founder_policy::Sanctuary* sanctuary) noexcept {
    return founder_policy::may_work(worker,w.tick)&&discovery::available(worker)&&!is_ill(worker)&&
        !discovery::is_researcher(knowledge,worker.id)&&land_walkable(w,worker.x,worker.y)&&
        !discovery::inside_sanctuary(worker,sanctuary)&&
        discovery::actor_knows(knowledge,worker,discovery::cordage)&&
        technology_effects::retained(knowledge,worker,discovery::cordage).level;
}
inline bool reserve(const wildlife::Wildlife& wild,const World& w,const discovery::State& knowledge,
        const Citizen& worker,const founder_policy::Sanctuary* sanctuary,std::uint64_t& reserved,
        material_demand::Index& demand,unsigned& pressure) noexcept {
    if(reserved||!eligible(w,knowledge,worker,sanctuary))return false;
    const auto tile=unsigned(worker.y)*width+worker.x;
    if(wild.developed[tile]||!plan(wild.raw_hides.bindings,tile,wild.tiles[tile].forage_stock).ready)return false;
    demand.build(w,sanctuary);
    pressure=material_demand::cordage_at(wild.raw_hides,demand,worker,tile).pressure();
    if(!pressure)return false;
    reserved=worker.id;return true;
}
inline bool commit(wildlife::Wildlife& wild,World& w,const discovery::State& knowledge,
        Citizen& worker,const founder_policy::Sanctuary* sanctuary,material_demand::Index& demand) noexcept {
    if(!w.tick||!eligible(w,knowledge,worker,sanctuary))return false;
    const auto tile=unsigned(worker.y)*width+worker.x;
    if(wild.developed[tile])return false;
    const auto known=technology_effects::retained(knowledge,worker,discovery::cordage);
    if(!known.community||!known.level)return false;
    auto& biomass=wild.tiles[tile].forage_stock;
    auto& stock=wild.raw_hides.bindings;
    demand.build(w,sanctuary);
    const auto shortage=material_demand::cordage_at(wild.raw_hides,demand,worker,tile);
    if(!shortage.pressure())return false;
    const auto before=biomass;
    return career::registry::admit_paid_task(career::registry::Role::material_processor,worker,w.tick,[&]() noexcept {
        if(!make(stock,tile,biomass))return false;
        worker.action=Action::process_material;
        if(sink)sink(context,{w.tick,worker.id,known.community,stock.produced,tile,before,biomass,shortage.required,shortage.supplied});
        return true;
    });
}
}
