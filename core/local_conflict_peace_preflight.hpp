#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Peaceful encounter precommit requires the unified MVP profile"
#endif
#include "local_conflict_consequence.hpp"
#include "local_conflict_receipt_provenance.hpp"
#include "care.hpp"
#include <bitset>

namespace genesis::local_conflict {
// Check the complete proposed peaceful batch *before* either person's paid
// action, physical stock, or illness/trauma evidence is mutated. The planned
// resource claimant pairs are disjoint and have distinct tile/resource keys.
// This does not invent an encounter, action, agreement or source of food.
inline bool peaceful_precommit_ready(const World& w,
        const EncounterReceipt* rows,std::size_t size,
        const PhysicalPolicy& authority,
        const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(!valid(authority)||(size&&!rows)||
       size>descendant_capacity/2||
       (sanctuary&&!founder_policy::valid(*sanctuary)))
        return false;
    // Revalidate the admission owner's disjoint-pair promise. A duplicate
    // participant in a corrupted evidence batch could otherwise spend one
    // action, then fail halfway through the second encounter.
    std::bitset<live_capacity> claimed{};
    for(std::size_t i=0;i<size;++i){
        const auto first=live_slot(w,rows[i].pair.actor);
        const auto second=live_slot(w,rows[i].pair.other);
        if(first<2||second<2||first>=live_capacity||
           second>=live_capacity||first==second||
           claimed.test(first)||claimed.test(second))return false;
        claimed.set(first);
        claimed.set(second);
        const auto& r=rows[i];
        const auto& p=r.peace;
        // The absence of an action is itself part of the immutable result:
        // a forged "none" must not evade replay of an actual peaceful move.
        // Replay the authoritative seeded decision against the CURRENT
        // physical world. A pending evidence sink may mutate its own receipt
        // or the shared stock between scheduling and the physical commit.
        // Reject both stale and fabricated peaceful actions, without
        // introducing new dice, coefficients, or mutable RNG state.
        if(r.tick!=w.tick||
           r.policy.decisions.winning_faces!=authority.decisions.winning_faces||
           r.policy.decisions.baseline!=authority.decisions.baseline||
           r.policy.escalation_faces!=authority.escalation_faces||
           r.policy.maximum_damage!=authority.maximum_damage)return false;
        EncounterReceipt expected{};
        if(!plan_encounter(w,r.pair,r.policy,r.actor_available,r.other_available,
                           sanctuary,expected)||
           expected.tick!=r.tick||expected.event!=r.event||
           expected.disposition!=r.disposition||
           expected.damage!=r.damage||expected.before!=r.before||
           expected.after!=r.after||
           !same_assessment(expected.actor.exposure,r.actor.exposure)||
           !same_assessment(expected.other,r.other)||
           expected.actor.winning_faces!=r.actor.winning_faces||
           expected.actor_traits!=r.actor_traits||
           expected.other_traits!=r.other_traits||
           expected.actor_need!=r.actor_need||
           expected.other_need!=r.other_need||
           expected.actor_health!=r.actor_health||
           expected.actor.choice!=r.actor.choice||
           expected.actor.gate_roll!=r.actor.gate_roll||
           expected.actor.choice_roll!=r.actor.choice_roll||
           expected.other_choice!=r.other_choice||
           expected.other_roll!=r.other_roll||
           expected.escalation_roll!=r.escalation_roll||
           expected.damage_roll!=r.damage_roll||
           expected.severity_roll!=r.severity_roll||
           expected.detail_roll!=r.detail_roll||
           expected.peace.kind!=p.kind||
           expected.peace.mover!=p.mover||
           expected.peace.destination_plus_one!=p.destination_plus_one||
           expected.peace.food_recipient!=p.food_recipient||
           expected.peace.food_before!=p.food_before||
           expected.peace.food_after!=p.food_after||
           expected.peace.hunger_before!=p.hunger_before||
           expected.peace.hunger_after!=p.hunger_after||
           expected.peace.water_recipient!=p.water_recipient||
           expected.peace.water_before!=p.water_before||
           expected.peace.water_after!=p.water_after||
           expected.peace.carried_before!=p.carried_before||
           expected.peace.carried_after!=p.carried_after)return false;
        if(p.kind==Peace::none)continue;
        if(r.disposition!=Disposition::non_escalating||
           (p.kind!=Peace::retreat&&p.kind!=Peace::negotiated_yield)||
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
