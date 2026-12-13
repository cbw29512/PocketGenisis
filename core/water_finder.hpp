#pragma once
#include "local_supply.hpp"

namespace genesis::water_finder {
inline constexpr unsigned version=1;
using Offer=local_supply::Offer;
inline Offer offer(const World& w,const discovery::State& knowledge,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!pollution_exposure::collecting(w)||!drinkable_water_location(w,worker.x,worker.y)||
       w.supplies.gathered_water==UINT64_MAX)return {};
    return local_supply::offer(w,knowledge,worker,sanctuary,discovery::water_sources,
        career::registry::Role::water_finder,true,[&](const Citizen& c) noexcept {
            return !drinkable_water_location(w,c.x,c.y)||!w.tiles[unsigned(c.y)*width+c.x].water;
        });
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
