#pragma once
#if !defined(PG_LAB_SHARED_HAZARD_EXPERIMENT) || !defined(PG_LAB_WILDLIFE_FATALITY_EXPERIMENT)
#error "Conflict consequence pilot requires shared hazard attribution"
#endif
#include "local_conflict_consequence.hpp"
#include "late_hazard_mortality.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "care.hpp"
#include "local_conflict_peace_preflight.hpp"
#endif
#include <utility>

namespace genesis::local_conflict {
// One scratch owner per experimental world, reset only at a committed
// checkpoint boundary. Not part of the Citizen or checkpoint schema.
// The caller must reserve durable evidence for the entire planned batch.
struct Phase {
    PairScratch pairs{};
    std::array<EncounterReceipt,descendant_capacity/2> receipts{};
    std::size_t size{};
    std::uint64_t last_tick{};
};
template<class Availability,class Reserve,class Admit=hazard_death::NoRawWoundAdmission>
inline bool execute_phase(World& w,Phase& phase,const PhysicalPolicy& rules,
        const founder_policy::Sanctuary* sanctuary,const Availability& available,
        const Reserve& reserve,bool& fatalities,bool water_only=false,const Admit& admit={}) noexcept {
    static_assert(noexcept(available(std::declval<const World&>(),Pair{},std::uint64_t{})),
                  "availability must be noexcept");
    static_assert(noexcept(reserve(static_cast<const EncounterReceipt*>(nullptr),std::size_t{})),
                  "evidence reservation must be noexcept");
    fatalities=false;
    if(!valid(rules)||!w.tick||w.tick<=phase.last_tick||
       w.tick>(event_payload_max-tile_groups)/tile_groups||
       w.descendant_count>w.descendants.size()||w.archive_count>w.archive.size()||
       w.descendant_count>w.archive.size()-w.archive_count||
       w.pregnancy_count>w.pregnancies.size())return false;
    // Ordinary mortality must already have completed; no unowned dead
    // target may make the shared finalizer fail after applying an injury.
    for(std::size_t i=0;i<w.descendant_count;++i)
        if(!w.descendants[i].health||w.descendants[i].health>100)return false;
    phase.size=0;
    // Stage every pair before mutating any target. Discovery owns disjoint
    // participants and the canonical one-pair-per-stock selection.
    if(!discover_pairs(w,phase.pairs,sanctuary,[&](Pair pair) noexcept {
        if(phase.size==phase.receipts.size())return false;
        auto& row=phase.receipts[phase.size];
        const auto& view=static_cast<const World&>(w);
        if(!plan_encounter(view,pair,rules,available(view,pair,pair.actor),
                           available(view,pair,pair.other),sanctuary,row))return false;
        ++phase.size;return true;
    },water_only))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // A failed handoff must not strand the yielding person after a paid
    // move. Check all disjoint physical outcomes before evidence reservation.
    if(!peaceful_precommit_ready(w,phase.receipts.data(),phase.size,rules,sanctuary))
        return false;
#endif
    if(phase.size&&!reserve(phase.receipts.data(),phase.size))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // The evidence sink must not change the runtime's actual admissible
    // response set. Seeded replay using a forged set alone cannot detect
    // whether the original availability callback permitted that choice.
    const auto& current=static_cast<const World&>(w);
    for(std::size_t i=0;i<phase.size;++i){
        const auto& row=phase.receipts[i];
        if(!selected_pair(phase.pairs,row.pair)||
           available(current,row.pair,row.pair.actor)!=row.actor_available||
           available(current,row.pair,row.pair.other)!=row.other_available)
            return false;
    }
    // Refuse any changed receipt before applying the first physical action.
    if(!peaceful_precommit_ready(w,phase.receipts.data(),phase.size,rules,sanctuary))
        return false;
#endif
    phase.last_tick=w.tick;
    hazard_death::HazardFatalities proof{};
    for(std::size_t i=0;i<phase.size;++i){
        const auto& row=phase.receipts[i];
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(row.peace.kind!=Peace::none){
            // The complete batch was reserved before any move or injury.
            // Pairs own disjoint people, so another pair cannot spend this
            // participant's action. Movement uses the shared land owner.
            const auto slot=live_slot(w,row.peace.mover);
            if(slot<2||slot>=live_capacity||!row.peace.destination_plus_one||
               row.peace.destination_plus_one>w.tiles.size()||row.damage)return false;
            auto& mover=w.descendants[slot-2];
            const auto destination=row.peace.destination_plus_one-1;
            if(mover.action!=Action::idle||mover.x!=row.pair.x||mover.y!=row.pair.y||
               !move_toward(w,mover,int(destination%width),int(destination/width))||
               mover.x!=destination%width||mover.y!=destination/width||
               mover.action!=Action::move)return false;
            if(row.peace.water_recipient){
                const auto target=live_slot(w,row.peace.water_recipient);
                if(row.pair.resource!=Resource::water||
                   row.peace.kind!=Peace::negotiated_yield||target<2||target>=live_capacity||
                   row.peace.water_recipient==mover.id)return false;
                auto& recipient=w.descendants[target-2];
                auto& stock=w.tiles[std::size_t(row.pair.y)*width+row.pair.x].water;
                const auto thirst=recipient.thirst;
                if(recipient.x!=row.pair.x||recipient.y!=row.pair.y||
                   stock!=row.peace.water_before||recipient.carried.water!=row.peace.carried_before||
                   !portable::collect_negotiated_water(w,recipient)||
                   stock!=row.peace.water_after||recipient.carried.water!=row.peace.carried_after||
                   recipient.thirst!=thirst||recipient.action!=Action::gather)return false;
            }
            if(row.peace.food_recipient){
                const auto target=live_slot(w,row.peace.food_recipient);
                if(row.pair.resource!=Resource::food||
                   row.peace.kind!=Peace::negotiated_yield||target<2||target>=live_capacity||
                   row.peace.food_recipient==mover.id)return false;
                auto& recipient=w.descendants[target-2];
                auto& stock=w.tiles[std::size_t(row.pair.y)*width+row.pair.x].food;
                if(recipient.action!=Action::idle||recipient.x!=row.pair.x||recipient.y!=row.pair.y||
                   recipient.hunger!=row.peace.hunger_before||stock!=row.peace.food_before||
                   !consume_resource(w,recipient,recipient.x,recipient.y,false)||
                   stock!=row.peace.food_after||recipient.hunger!=row.peace.hunger_after||
                   recipient.action!=Action::eat)return false;
            }
        }
#endif
        if(!row.damage)continue;
        const auto slot=live_slot(w,row.pair.other);
        if(slot<2||slot==live_capacity||
           w.descendants[slot-2].health!=row.before||
           !proof.apply(w,slot-2,row.event,injury::Source::violence,row.damage,true,sanctuary,
               [&](const World& world,const Citizen& patient,std::uint64_t id,
                   const injury::Receipt& hit) noexcept {
                   return admit(world,patient,id,hit,row.damage_roll);
               })||
           w.descendants[slot-2].health!=row.after)return false;
        fatalities|=!row.after;
    }
    // Only the common mortality owner compacts slots or writes death records.
    return !fatalities||hazard_death::finalize_late(w,proof);
}
}
