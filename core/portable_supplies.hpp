#pragma once
#include "world.hpp"
#include "potable_water_access.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "pollution_exposure.hpp"
#endif
#ifdef PG_SKILLS_PROBE
#include "skill_lesson.hpp"
#endif
#include <cstdlib>

namespace genesis::portable {
// Lab-only abstract hand-carried food and small vessel of water. Actual
// vessel acquisition, capacity, contamination and durability are future
// technology prerequisites; never activate this as a production rule yet.
inline constexpr std::uint64_t perish_ticks=240;
inline constexpr unsigned local_surplus=12;
// A bounded food load only; the existing water vessel is not enlarged.
inline unsigned food_capacity(const Citizen& c) noexcept {
#ifdef PG_INHERITED_STRENGTH_PROBE
    const auto strength=adjusted_potential(c,c.strength,Capability::strength);
    return strength<25?1u:strength>=75?3u:carried_food_capacity;
#else
    (void)c;return carried_food_capacity;
#endif
}
inline unsigned food_capacity(const Citizen& c,std::uint64_t tick) noexcept {
#ifdef PG_INHERITED_STRENGTH_PROBE
    const auto strength=effective_score(c,c.strength,tick,Capability::strength);
    return strength<25?1u:strength>=75?3u:carried_food_capacity;
#else
    (void)tick;return food_capacity(c);
#endif
}
// Validate against lifetime maximum. A declining elder can finish using
// existing stock but cannot collect above their current capacity.
inline bool valid(const Citizen& c) noexcept {
    return c.carried.food<=food_capacity(c)&&c.carried.water<=carried_water_capacity&&
           bool(c.carried.food)==bool(c.carried.food_until)
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           &&bool(c.carried.water)==bool(c.carried.water_source_plus_one)
           &&c.carried.water_source_plus_one<=std::size_t(width)*height
           &&(c.carried.water||!c.carried.water_source_burden)
#endif
           ;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A duty away from ordinary supply requires actual portable portions.
// This is readiness, not consumption: shared survival/care still owns
// all debits and need relief. Do not infer a ration from local knowledge,
// a promised delivery, a spoiled portion or a second inventory.
inline bool ration_ready(const Citizen& c,std::uint64_t tick) noexcept {
    return valid(c)&&c.carried.food&&c.carried.food_until>tick&&c.carried.water&&
        c.carried.water_source_plus_one;
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A negotiated final portion is exceptional collection, not ordinary
// surplus gathering. Use the same portable custody and pollution owner.
inline bool negotiated_water_ready(const World& w,const Citizen& c) noexcept {
    return pollution_exposure::late_collection(w)&&c.id>=3&&c.health&&
        c.action==Action::idle&&c.thirst>=12&&c.x<width&&c.y<height&&valid(c)&&
        !c.carried.water&&!c.carried.water_source_plus_one&&!c.carried.water_source_burden&&
        drinkable_water_location(w,c.x,c.y)&&
        w.tiles[std::size_t(c.y)*width+c.x].water==1&&w.supplies.gathered_water<UINT64_MAX;
}
inline bool collect_negotiated_water(World& w,Citizen& c) noexcept {
    if(!negotiated_water_ready(w,c))return false;
    const auto tile=unsigned(c.y)*width+c.x;
    auto& stock=w.tiles[tile].water;
    if(!pollution_exposure::gather_water(w,c,tile,stock,true))return false;
    --stock;++c.carried.water;++w.supplies.gathered_water;
    c.action=Action::gather;
    return true;
}
#endif
inline void expire(World& w,Citizen& c) noexcept {
    if(c.carried.food&&w.tick>=c.carried.food_until){
        w.supplies.spoiled_food+=c.carried.food;
        c.carried.food=0;c.carried.food_until=0;
    }
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Authoritative one-portion debit, shared by ordinary gathering and paid
// delivery. Never refresh an old batch or overfill a recipient.
inline bool collect_food_portions(World& w,Citizen& recipient,unsigned source,unsigned portions) noexcept {
    if(source>=w.tiles.size()||!valid(recipient)||!recipient.health||!portions||
       recipient.carried.food>=food_capacity(recipient,w.tick)||
       portions>food_capacity(recipient,w.tick)-recipient.carried.food||
       w.tiles[source].food<=local_surplus||portions>w.tiles[source].food-local_surplus||
       w.tick>UINT64_MAX-perish_ticks||w.supplies.gathered_food>UINT64_MAX-portions)return false;
    w.tiles[source].food-=portions;recipient.carried.food+=portions;w.supplies.gathered_food+=portions;
    if(!recipient.carried.food_until)recipient.carried.food_until=w.tick+perish_ticks;
    return true;
}
inline bool collect_food_portion(World& w,Citizen& recipient,unsigned source) noexcept {
    return collect_food_portions(w,recipient,source,1);
}
#endif
inline bool gather(World& w,Citizen& c,bool allow_food=true) noexcept {
    if(!valid(c)||c.action!=Action::idle||c.health<50||c.hunger>=12||c.thirst>=12||
       life_stage(c,w.tick)<LifeStage::adolescent||c.x>=width||c.y>=height)return false;
    expire(w,c);
    auto& t=w.tiles[std::size_t(c.y)*width+c.x];
    // One debit and one action. Leave a small local reserve for others.
    if(c.carried.water<carried_water_capacity&&t.water>local_surplus&&
       drinkable_water_location(w,c.x,c.y)&&
       w.supplies.gathered_water<std::numeric_limits<std::uint64_t>::max()){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // The integrated step owns source context even outside disease pulses.
        if(!pollution_exposure::gather_water(w,c,unsigned(c.y)*width+c.x,t.water))return false;
#endif
        --t.water;++c.carried.water;++w.supplies.gathered_water;
    }else if(allow_food&&
#ifdef PG_PORTABLE_USE_FIRST_PROBE
             // Collect one near-term portion only when appetite has begun
             // to rise. Never refill an unused batch simply because idle.
             !c.carried.food&&c.hunger>=6&&
#endif
             c.carried.food<food_capacity(c,w.tick)&&t.food>local_surplus&&
             w.tick<=std::numeric_limits<std::uint64_t>::max()-perish_ticks&&
             w.supplies.gathered_food<std::numeric_limits<std::uint64_t>::max()){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(!collect_food_portion(w,c,unsigned(c.y)*width+c.x))return false;
#else
        --t.food;++c.carried.food;++w.supplies.gathered_food;
        // Adding new food must not extend the older batch's shelf life.
        if(!c.carried.food_until)c.carried.food_until=w.tick+perish_ticks;
#endif
#if defined(PG_SKILLS_PROBE) && !defined(PG_PORTABLE_USE_FIRST_PROBE)
        // The bonus is real additional harvesting, never invented stock.
        if(skills::yield_bonus(c.skills,skills::Id::gathering)&&
           c.carried.food<food_capacity(c,w.tick)&&t.food>local_surplus&&
           w.supplies.gathered_food<std::numeric_limits<std::uint64_t>::max()){
            --t.food;++c.carried.food;++w.supplies.gathered_food;
        }
#endif
#ifdef PG_SKILLS_PROBE
        // Use-first restricts stock collection, not learning from paid work.
        // Preserve one portion per action and award existing gathering XP
        // only for the successful food debit, never a denied attempt.
#if defined(PG_D1000_RESEARCH_PROBE)
        if(c.id>=3)
#endif
            skills::award(c.skills,skills::Id::gathering,skills::learning_rate(c,w.tick));
#endif
    }else return false;
    c.action=Action::gather;return true;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// Called only after ordinary survival, care and rest. Reuse the same
// portable gathering transaction, expiry, source provenance and reserve
// policy. A fully supplied active soldier keeps an idle action for late
// military work; a missing ration never creates stock or relief.
inline bool prepare_service_ration(World& w,Citizen& c,bool allow_food) noexcept {
    if(c.action!=Action::idle||!c.health||!valid(c)||
       !valid_military_service(c,w.tick)||
       c.military_service.status!=military::service::Status::active||
       !military::service::runtime_admitted(c.military_service))return false;
    if(ration_ready(c,w.tick))return true;
    return gather(w,c,allow_food);
}
#endif
// This is only the stock debit. The shared care/consumption transaction
// applies need relief and assigns the provider's action exactly once.
inline bool take(World& w,const Citizen& recipient,Citizen& provider,bool water) noexcept {
    if(!provider.health||provider.action!=Action::idle||recipient.action!=Action::idle||
       (water?recipient.thirst:recipient.hunger)<12||
       std::abs(int(recipient.x)-int(provider.x))+std::abs(int(recipient.y)-int(provider.y))>1)return false;
    if(!valid(provider))return false;
    expire(w,provider);
    auto& stock=water?provider.carried.water:provider.carried.food;
    if(!stock)return false;
    auto& consumed=water?w.supplies.consumed_water:w.supplies.consumed_food;
    auto& shared=water?w.supplies.shared_water:w.supplies.shared_food;
    const auto gathered=water?w.supplies.gathered_water:w.supplies.gathered_food;
    const auto spoiled=water?std::uint64_t{0}:w.supplies.spoiled_food;
    // A portable debit must have an unused physical credit. Reject an
    // inconsistent ledger before publishing consumption or exposure.
    if(!valid(provider)||consumed>=gathered||spoiled>=gathered-consumed||
       shared>consumed)return false;
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    // Retired death snapshots retain inaccessible stock. Their persisted
    // credits cannot fund a living Pixel's portable consumption.
    const auto archived=water?w.supplies.external_dead_water:w.supplies.external_dead_food;
    if(archived>=gathered-consumed-spoiled)return false;
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(water&&!pollution_exposure::consume_carried(w,recipient,provider))return false;
#endif
    --stock;
    ++consumed;
    if(recipient.id!=provider.id)++shared;
    if(!provider.carried.food)provider.carried.food_until=0;
    return true;
}
struct Holdings {std::uint64_t food{},water{},dead_food{},dead_water{};};
inline Holdings holdings(const World& w) noexcept {
    Holdings h{};
    auto add=[&](const Citizen& c){h.food+=c.carried.food;h.water+=c.carried.water;};
    for(const auto& c:w.founders)add(c);
    for(std::size_t i=0;i<w.descendant_count;++i)add(w.descendants[i]);
    // Death snapshots retain unused quantities; they are inaccessible, not
    // silently erased or respawned. Physical salvage is a later transaction.
    for(std::size_t i=0;i<w.archive_count;++i){
        h.dead_food+=w.archive[i].citizen.carried.food;
        h.dead_water+=w.archive[i].citizen.carried.water;
    }
    return h;
}
inline bool valid_ledger(const World& w) noexcept {
    if(w.descendant_count>descendant_capacity||w.archive_count>history_capacity)return false;
    const auto h=holdings(w);const auto& s=w.supplies;
    if(s.shared_food>s.consumed_food||s.shared_water>s.consumed_water||
       s.consumed_food>s.gathered_food||s.consumed_water>s.gathered_water||
       s.spoiled_food>s.gathered_food-s.consumed_food)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(s.community_ration_food>s.gathered_food)return false;
#endif
    auto food=s.gathered_food-s.consumed_food-s.spoiled_food;
    auto water=s.gathered_water-s.consumed_water;
#ifdef PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
    if(s.external_dead_food>food||s.external_dead_water>water)return false;
    food-=s.external_dead_food;water-=s.external_dead_water;
#endif
    // Resident holdings are bounded by the physical population capacity.
    return food==h.food+h.dead_food&&water==h.water+h.dead_water;
}
}
