#pragma once
#include "local_supply.hpp"
#include "wildlife_food.hpp"
#include "food_store.hpp"
#include "food_work_evidence.hpp"
namespace genesis::forager {
inline constexpr unsigned version=1;
using Offer=local_supply::Offer;
inline bool food_shortage(const World& w,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,const Citizen& c) noexcept {
    const auto tile=construction::location(c);
    if(tile>=w.tiles.size()||w.tiles[tile].food||wild.tiles[tile].meat)return false;
    for(unsigned i=0;i<construction::store_count;++i)
        if(!storage::allow_portable_food_at(w,c,sites.sites[construction::store_slot(i)],
                                           storage::local_state(stores,i)))return false;
    return true;
}
inline Offer offer(const World& w,const discovery::State& knowledge,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick>UINT64_MAX-portable::perish_ticks||w.supplies.gathered_food==UINT64_MAX)return {};
    return local_supply::offer(w,knowledge,worker,sanctuary,discovery::food_identification,
        career::registry::Role::forager,false,[&](const Citizen& c) noexcept {
            return portable::food_capacity(c,w.tick)&&food_shortage(w,sites,stores,wild,c);
        });
}
inline bool work(World& w,const discovery::State& knowledge,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto chosen=offer(w,knowledge,sites,stores,wild,worker,sanctuary);
    if(!chosen.recipient)return false;
    const auto slot=live_slot(w,chosen.recipient);
    if(slot<2||slot>=live_capacity)return false;
    auto& recipient=w.descendants[slot-2];
    const auto tile=unsigned(worker.y)*width+worker.x;
    const auto before=w.tiles[tile].food;
    const auto actual=technology_effects::retained(knowledge,worker,discovery::food_identification);
    return career::registry::admit_paid_task(career::registry::Role::forager,worker,w.tick+1,[&]() noexcept {
        if(!portable::collect_food_portion(w,recipient,tile))return false;
        worker.action=Action::gather;
        skills::award(worker.skills,skills::Id::gathering,skills::learning_rate(worker,w.tick));
        food_work::record(food_work::Delivery{w.tick+1,worker.id,recipient.id,actual.community,
            recipient.carried.food_until,w.supplies.gathered_food,tile,unsigned(recipient.y)*width+recipient.x,
            chosen.level,before,w.tiles[tile].food});
        return true;
    });
}
}
