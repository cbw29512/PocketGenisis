#pragma once
#include "forager.hpp"
namespace genesis::animal_tracking {
inline constexpr unsigned version=1;
inline constexpr std::uint64_t lifetime(unsigned level) noexcept {
    return tracking_base_ticks+tracking_base_ticks*probability::operating_level(level).benefit/probability::full;
}
struct Offer {std::uint64_t recipient{},community{};unsigned level{},pressure{},species{},count{};};
inline Offer offer(const World& w,const discovery::State& knowledge,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,const Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick>UINT64_MAX-tracking_max_ticks-1||!founder_policy::may_work(worker,w.tick)||
       !discovery::available(worker)||is_ill(worker)||discovery::inside_sanctuary(worker,sanctuary)||
       !land_walkable(w,worker.x,worker.y)||discovery::is_researcher(knowledge,worker.id)||
       !career::work_time::can_credit(worker.career_time,unsigned(career::registry::Role::animal_tracker),w.tick+1))return {};
    const auto* holder=discovery::holder_at(knowledge,worker.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::animal_tracking)))return {};
    const auto retained=technology_effects::retained(knowledge,worker,discovery::animal_tracking);
    if(!retained.level)return {};
    const auto source=construction::location(worker);
    if(wild.developed[source]||w.tiles[source].food>wildlife::hunting_food_threshold)return {};
    // Read actual animals only on the tile occupied by the worker. The
    // observation is information, not a slaughter, reserve or created animal.
    unsigned species=0;
    while(species<unsigned(wildlife::wolf)&&!wild.tiles[source].count[species])++species;
    if(species>=unsigned(wildlife::wolf))return {};
    Offer best{};
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& c=w.descendants[i];
        if(c.id==worker.id||c.health<50||life_stage(c,w.tick)!=LifeStage::adult||
           c.hunger<12||c.carried.food||distance_between(worker,c)!=1||
           !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||
           !valid_tracking_memory(c,w.tick)||c.remembered.prey_until>w.tick||
           !forager::food_shortage(w,sites,stores,wild,c))continue;
        const auto target=construction::location(c);
        if(!wild.developed[target]&&wildlife::prey_available(wild.tiles[target]))continue;
        const auto pressure=unsigned(c.hunger)*100;
        if(pressure>best.pressure||(pressure==best.pressure&&c.id<best.recipient))
            best={c.id,retained.community,retained.level,pressure,species,wild.tiles[source].count[species]};
    }
    return best;
}
inline bool work(World& w,const discovery::State& knowledge,const construction::State& sites,
        const storage::State& stores,const wildlife::Wildlife& wild,Citizen& worker,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto chosen=offer(w,knowledge,sites,stores,wild,worker,sanctuary);
    if(!chosen.recipient)return false;
    const auto slot=live_slot(w,chosen.recipient);
    if(slot<2||slot>=live_capacity)return false;
    auto& recipient=w.descendants[slot-2];
    const auto tile=construction::location(worker),target=construction::location(recipient);
    return career::registry::admit_paid_task(career::registry::Role::animal_tracker,worker,w.tick+1,[&]() noexcept {
        const auto old_tile=recipient.remembered.prey;
        const auto old_expiry=recipient.remembered.prey_until;
        recipient.remembered.prey=static_cast<std::uint16_t>(tile+1);
        recipient.remembered.prey_until=w.tick+1+lifetime(chosen.level);
        worker.action=Action::prospect;
        food_work::record(food_work::Track{w.tick+1,worker.id,recipient.id,chosen.community,old_expiry,
            recipient.remembered.prey_until,tile,target,chosen.level,chosen.species,chosen.count,old_tile});
        return true;
    });
}
}
