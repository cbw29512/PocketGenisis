#pragma once
#include "hide_processing.hpp"
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "land_movement.hpp"

namespace genesis::hides::runtime {
inline constexpr unsigned version=1;
// A qualified, available worker performs the existing abstract material
// conversion in the survival scheduler's discretionary action slot.
// No new manufacturing recipe, bonus, equipment or military readiness.
struct Receipt {
    std::uint64_t tick{},actor{},community{};
    unsigned tile{},water_before{},water_after{},stone_before{},stone_after{};
    std::uint64_t converted{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool work(Store& stock,World& w,const discovery::State& knowledge,
                 Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!stock.count||!w.tick||w.tick==UINT64_MAX||
       !founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
       is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||
       discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||
       !discovery::actor_knows(knowledge,worker,discovery::hide_processing))return false;
    const auto known=technology_effects::retained(knowledge,worker,discovery::hide_processing);
    if(!known.community||!known.level)return false;
    const auto tile=std::size_t(worker.y)*width+worker.x;
    bool raw=false;
    for(unsigned i=0;i<stock.count&&i<slots;++i)
        if(stock.lots[i].tile==tile&&stock.lots[i].expires>w.tick){raw=true;break;}
    if(!raw)return false;
    auto& resources=w.tiles[tile];
    const auto water=resources.water,stone=resources.stone;
    return career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick+1,[&]() noexcept {
            unsigned budget=1;
            if(!prepare_one(stock,w.tick,tile,resources,budget,true))return false;
            // A non-idle action also excludes later research and construction.
            worker.action=Action::process_material;
            if(sink)sink(context,{w.tick+1,worker.id,known.community,unsigned(tile),
                water,resources.water,stone,resources.stone,stock.converted});
            return true;
        });
}
}
