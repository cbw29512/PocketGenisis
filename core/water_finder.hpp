#pragma once
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "portable_supplies.hpp"
#include "care.hpp"
#include "land_movement.hpp"

namespace genesis::water_finder {
inline constexpr unsigned version=1;
struct Offer {std::uint64_t recipient{};unsigned pressure{},level{};};
// A real adjacent, thirsty Pixel without accessible local water is a
// service vacancy. Fill that Pixel's existing one-portion vessel directly
// from the worker's source; no transfer through a fictitious tile stock.
inline Offer offer(const World& w,const discovery::State& knowledge,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX||!pollution_exposure::collecting(w)||
       !founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
       is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||
       !land_walkable(w,worker.x,worker.y)||
       !drinkable_water_location(w,worker.x,worker.y)||
       discovery::is_researcher(knowledge,worker.id)||
       !career::work_time::can_credit(worker.career_time,unsigned(career::registry::Role::water_finder),w.tick+1)||
       w.supplies.gathered_water==UINT64_MAX)return {};
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::water_sources)))return {};
    const auto level=technology_effects::retained(knowledge,worker,discovery::water_sources).level;
    if(!level)return {};
    const auto tile=unsigned(worker.y)*width+worker.x;
    if(w.tiles[tile].water<=portable::local_surplus)return {};
    Offer best{};
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(c.id==worker.id||!c.health||life_stage(c,w.tick)<LifeStage::adolescent||c.thirst<12||c.carried.water||!portable::valid(c)||
           distance_between(worker,c)!=1||!land_walkable(w,c.x,c.y)||
           discovery::inside_sanctuary(c,sanctuary)||
           (drinkable_water_location(w,c.x,c.y)&&w.tiles[unsigned(c.y)*width+c.x].water))continue;
        const auto demand=unsigned(c.thirst)*100;
        if(demand>best.pressure||(demand==best.pressure&&c.id<best.recipient))
            best={c.id,demand,level};
    }
    return best;
}
inline bool work(World& w,const discovery::State& knowledge,Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto chosen=offer(w,knowledge,worker,sanctuary);
    if(!chosen.recipient)return false;
    const auto slot=live_slot(w,chosen.recipient);
    if(slot<2||slot>=live_capacity)return false;
    auto& recipient=w.descendants[slot-2];
    const auto tile=unsigned(worker.y)*width+worker.x;
    auto& stock=w.tiles[tile].water;
    return career::registry::admit_paid_task(career::registry::Role::water_finder,worker,w.tick+1,[&]() noexcept {
        if(!pollution_exposure::gather_water(w,recipient,tile,stock,false,worker.id,chosen.level))return false;
        --stock;++recipient.carried.water;++w.supplies.gathered_water;
        worker.action=Action::gather;
        return true;
    });
}
}
