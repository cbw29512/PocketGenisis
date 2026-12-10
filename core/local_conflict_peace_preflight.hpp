#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Peaceful encounter precommit requires the unified MVP profile"
#endif
#include "local_conflict_consequence.hpp"
#include "care.hpp"

namespace genesis::local_conflict {
// Check the complete proposed peaceful batch *before* either person's paid
// action, physical stock, or illness/trauma evidence is mutated. The planned
// resource claimant pairs are disjoint and have distinct tile/resource keys.
// This does not invent an encounter, action, agreement or source of food.
inline bool peaceful_precommit_ready(const World& w,
        const EncounterReceipt* rows,std::size_t size,
        const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if((size&&!rows)||(sanctuary&&!founder_policy::valid(*sanctuary)))
        return false;
    for(std::size_t i=0;i<size;++i){
        const auto& r=rows[i];
        const auto& p=r.peace;
        if(p.kind==Peace::none)continue;
        if((p.kind!=Peace::retreat&&p.kind!=Peace::negotiated_yield)||
           r.damage||r.pair.x>=width||r.pair.y>=height||
           p.mover<3||(p.mover!=r.pair.actor&&p.mover!=r.pair.other)||
           !p.destination_plus_one||p.destination_plus_one>w.tiles.size()||
           (p.food_recipient&&p.water_recipient))return false;
        const auto* mover=live_citizen(w,p.mover);
        const unsigned destination=p.destination_plus_one-1;
        const int x=int(destination%width),y=int(destination/width);
        if(!mover||!mover->health||mover->action!=Action::idle||
           mover->x!=r.pair.x||mover->y!=r.pair.y||
           std::abs(int(mover->x)-x)+std::abs(int(mover->y)-y)!=1||
           !land_walkable(w,x,y)||!sanctuary_step_allowed(w,mover->x,mover->y,x,y)||
           (sanctuary&&founder_policy::contains(*sanctuary,x,y)))
            return false;
        if(p.kind==Peace::retreat&&(p.food_recipient||p.water_recipient))
            return false;
        if(!p.food_recipient&&!p.water_recipient)continue;
        const auto recipient_id=p.food_recipient?p.food_recipient:p.water_recipient;
        if(recipient_id==p.mover||
           (recipient_id!=r.pair.actor&&recipient_id!=r.pair.other))
            return false;
        const auto* recipient=live_citizen(w,recipient_id);
        if(!recipient||!recipient->health||recipient->action!=Action::idle||
           recipient->x!=r.pair.x||recipient->y!=r.pair.y||
           p.kind!=Peace::negotiated_yield)return false;
        const auto tile=std::size_t(r.pair.y)*width+r.pair.x;
        if(p.food_recipient){
            if(r.pair.resource!=Resource::food||p.food_before!=1||
               p.food_after!=0||w.tiles[tile].food!=p.food_before||
               p.hunger_before<12||recipient->hunger!=p.hunger_before||
               p.hunger_after!=p.hunger_before-12)return false;
        }else{
            if(r.pair.resource!=Resource::water||p.water_before!=1||
               p.water_after!=0||p.carried_before!=0||p.carried_after!=1||
               w.tiles[tile].water!=p.water_before||
               recipient->carried.water!=p.carried_before||
               !portable::negotiated_water_ready(w,*recipient))
                return false;
        }
    }
    return true;
}
} // namespace genesis::local_conflict
