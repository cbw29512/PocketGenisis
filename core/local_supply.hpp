#pragma once
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "portable_supplies.hpp"
#include "care.hpp"
#include "land_movement.hpp"
namespace genesis::local_supply {
inline constexpr unsigned version=1;
struct Offer {std::uint64_t recipient{};unsigned pressure{},level{};};
// One shared eligibility and local shortage owner for finite deliveries.
// Specific resources still retain their existing physical debit and
// custody rules. Neither a discovery nor a claimed vacancy creates stock.
template<class Shortage>
inline Offer offer(const World& w,const discovery::State& knowledge,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary,discovery::Tech tech,career::registry::Role role,
        bool water,const Shortage& shortage) noexcept {
    if(w.tick==UINT64_MAX||!founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
       is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||
       !land_walkable(w,worker.x,worker.y)||discovery::is_researcher(knowledge,worker.id)||
       !career::work_time::can_credit(worker.career_time,unsigned(role),w.tick+1))return {};
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(tech)))return {};
    const auto level=technology_effects::retained(knowledge,worker,tech).level;
    if(!level)return {};
    const auto tile=unsigned(worker.y)*width+worker.x;
    if((water?w.tiles[tile].water:w.tiles[tile].food)<=portable::local_surplus)return {};
    Offer best{};
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        const auto need=water?c.thirst:c.hunger;
        if(c.id==worker.id||!c.health||life_stage(c,w.tick)<LifeStage::adolescent||need<12||
           (water?c.carried.water:c.carried.food)||!portable::valid(c)||
           distance_between(worker,c)!=1||!land_walkable(w,c.x,c.y)||
           discovery::inside_sanctuary(c,sanctuary)||!shortage(c))continue;
        const auto demand=unsigned(need)*100;
        if(demand>best.pressure||(demand==best.pressure&&c.id<best.recipient))
            best={c.id,demand,level};
    }
    return best;
}
}
