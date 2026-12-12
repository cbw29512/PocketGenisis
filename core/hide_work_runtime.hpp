#pragma once
#include "hide_processing.hpp"
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "land_movement.hpp"
#include "resource_search.hpp"
#include "material_demand.hpp"

namespace genesis::hides::runtime {
inline constexpr unsigned version=3;
// A qualified, available worker performs the existing abstract material
// conversion in the survival scheduler's discretionary action slot.
// No new manufacturing recipe, bonus, equipment or military readiness.
struct Receipt {
    std::uint64_t tick{},actor{},community{};
    unsigned tile{},water_before{},water_after{},stone_before{},stone_after{};
    std::uint64_t converted{};
    unsigned required{},supplied{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline bool eligible(const Store& stock,const World& w,const discovery::State& knowledge,
                     const Citizen& worker,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!stock.count||stock.fault||
       !founder_policy::may_work(worker,w.tick)||!discovery::available(worker)||
       is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||
       discovery::is_researcher(knowledge,worker.id)||
       !land_walkable(w,worker.x,worker.y)||
       !discovery::actor_knows(knowledge,worker,discovery::hide_processing))return false;
    const auto known=technology_effects::retained(knowledge,worker,discovery::hide_processing);
    return known.community&&known.level;
}
// Survival may reserve a local worker or spend an actual movement action.
// No material, experience or occupational exposure is paid at reservation.
inline bool reserve_or_seek(const Store& stock,World& w,const discovery::State& knowledge,
        Citizen& worker,const founder_policy::Sanctuary* sanctuary,
        std::uint64_t& reserved,material_demand::Index& demand,unsigned& pressure) noexcept {
    if(reserved||w.tick==UINT64_MAX||!eligible(stock,w,knowledge,worker,sanctuary))return false;
    demand.build(w,sanctuary);
    const auto tile=std::size_t(worker.y)*width+worker.x;
    const auto& resources=w.tiles[tile];
    const auto shortage=material_demand::hides_at(stock,demand,worker,tile).pressure();
    if(!shortage||!plan(stock,w.tick,tile,resources).ready){
        // No remote debit or teleport. Avoid pathfinding when no usable
        // stock is within even the lower-bound geometric travel radius.
        if(worker.hunger>8||worker.thirst>8)return false;
        const auto radius=awareness_radius(worker,w.tick);
        bool nearby=false;
        for(unsigned i=0;i<stock.count&&i<slots;++i){
            const auto& lot=stock.lots[i];
            if(lot.tile>=w.tiles.size())return false;
            const auto distance=std::abs(int(worker.x)-int(lot.tile%width))+
                                std::abs(int(worker.y)-int(lot.tile/width));
            if(distance&&distance<=radius&&lot.expires>w.tick&&
               lot.expires-w.tick>unsigned(distance)&&material_demand::hides_at(stock,demand,worker,lot.tile).pressure()&&
               plan(stock,w.tick,lot.tile,w.tiles[lot.tile]).ready){
                nearby=true;break;
            }
        }
        if(!nearby)return false;
        const auto target=find_local_resource(w,worker.x,worker.y,
            [&](std::size_t at,const Tile& local) noexcept {
                if(sanctuary&&founder_policy::contains(*sanctuary,at%width,at/width))return false;
                const auto candidate=plan(stock,w.tick,at,local);
                if(!candidate.ready||!material_demand::hides_at(stock,demand,worker,at).pressure())return false;
                const auto distance=std::abs(int(worker.x)-int(at%width))+
                                    std::abs(int(worker.y)-int(at/width));
                return stock.lots[candidate.raw].expires-w.tick>unsigned(distance);
            },radius);
        // A longer detour or a competing consumer can still invalidate the
        // destination. Re-evaluate next tick; movement earns no paid credit.
        if(!target.found)return false;
        pressure=material_demand::hides_at(stock,demand,worker,unsigned(target.y)*width+target.x).pressure();
        return pressure&&move_toward(w,worker,target.x,target.y);
    }
    pressure=shortage;reserved=worker.id;return true;
}
// The economy phase calls this only after higher priority stock/labor
// transactions. Recheck current knowledge, health, location and expiry.
inline bool commit(Store& stock,World& w,const discovery::State& knowledge,
        Citizen& worker,const founder_policy::Sanctuary* sanctuary,material_demand::Index& demand) noexcept {
    if(!w.tick||!eligible(stock,w,knowledge,worker,sanctuary))return false;
    const auto known=technology_effects::retained(knowledge,worker,discovery::hide_processing);
    const auto tile=std::size_t(worker.y)*width+worker.x;
    demand.build(w,sanctuary);
    const auto shortage=material_demand::hides_at(stock,demand,worker,tile);
    if(!shortage.pressure())return false;
    auto& resources=w.tiles[tile];
    const auto water=resources.water,stone=resources.stone;
    return career::registry::admit_paid_task(career::registry::Role::material_processor,
        worker,w.tick,[&]() noexcept {
            unsigned budget=1;
            if(!prepare_one(stock,w.tick,tile,resources,budget,true))return false;
            // Record only the completed action, never the reservation.
            worker.action=Action::process_material;
            if(sink)sink(context,{w.tick,worker.id,known.community,unsigned(tile),
                water,resources.water,stone,resources.stone,stock.converted,shortage.required,shortage.supplied});
            return true;
        });
}
}
