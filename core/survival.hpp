#pragma once
#include "founder_recovery.hpp"
#include "land_movement.hpp"
#include "resource_search.hpp"
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
#include "local_conflict_observation.hpp"
#endif
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
#include "family_partner_seek.hpp"
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
#include "resource_memory.hpp"
#endif
#ifdef PG_SCARCITY_EXPLORATION_PROBE
#include "scarcity_exploration.hpp"
#endif
#ifdef PG_UTILITY_AI_PROBE
#include "utility_ai.hpp"
#endif
#ifdef PG_FATIGUE_PROBE
#include "fatigue.hpp"
#endif
#include <algorithm>

namespace genesis {
// Shared authoritative survival transaction for every active citizen.
struct NoDiscretionaryWork {
    bool operator()(const World&,const Citizen&) const noexcept {return false;}
};
// Default policy preserves the existing resource search. Alternate edible
// sources can participate in the same bounded nearest-tile query.
template<class Food>
inline ResourceTarget seek_food(const World& w,const Citizen& c,const Food&) noexcept {
    return find_resource(w,c,false);
}
// Optional local food policy can suppress redundant portable gathering.
template<class Food>
inline bool allow_portable_food(const World&,const Citizen&,const Food&) noexcept {return true;}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
template<class Food>
inline bool issue_service_ration(World&,Citizen&,const Food&) noexcept{return false;}
#endif
template<class Work,class Food=NoReserveFood>
inline void act_survival_with_work(World& w,Citizen& f,Citizen* dependent,const Work& work,const Food& reserve_food={}
#ifdef PG_UTILITY_AI_PROBE
                                  ,const utility_ai::Context& motivation={}
#endif
#ifdef PG_FAMILY_PROVISIONING_PROBE
                                  ,bool needs_prepared=false
#endif
                                  ) noexcept {
#ifdef PG_RESOURCE_MEMORY_PROBE
    resource_memory::observe(w,f);
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    portable::expire(w,f);
#endif
#ifdef PG_FAMILY_PROVISIONING_PROBE
    if(!needs_prepared)accrue_needs(w,f);
#else
    accrue_needs(w,f);
#endif
#ifdef PG_FATIGUE_PROBE
    fatigue::accrue(f,w.tick);
#ifdef PG_LAB_THERMAL_EXPERIMENT
    thermal::accrue_fatigue(w,f);
#endif
#endif
#ifdef PG_FAMILY_PROVISIONING_PROBE
    // A child already fed or accompanied by an adult has spent this action.
    if(needs_prepared&&f.action!=Action::idle)return;
#endif
    const bool urgent=urgent_need(f);
    const bool water=priority::water_first(f);
    const bool founder=is_founder(f);
    const bool travel=founder_can_travel(f,w.tick);
    if(urgent) {
#ifdef PG_CARE_TRIAGE_PROBE
        // A successful actual care debit spends this action; if no supply
        // is available or the caregiver is stressed, ordinary survival wins.
        if(dependent&&give_care(w,f,dependent,reserve_food))return;
#endif
        if(consume_with_reserve(w,f,f,water,reserve_food)) return;
        auto target=water?find_resource(w,f,true):seek_food(w,f,reserve_food);
        if(target.found&&travel&&move_toward(w,f,target.x,target.y))return;
        // A missing primary resource must not prevent meeting another urgent need.
        const bool secondary_urgent=(water?f.hunger:f.thirst)>=12;
        if(secondary_urgent) {
            if(consume_with_reserve(w,f,f,!water,reserve_food)) return;
            target=!water?find_resource(w,f,true):seek_food(w,f,reserve_food);
            if(target.found&&travel&&move_toward(w,f,target.x,target.y))return;
        }
#ifdef PG_RESOURCE_MEMORY_PROBE
        if(travel){
            target=resource_memory::recall(f,water);
            if(!target.found&&secondary_urgent)target=resource_memory::recall(f,!water);
            if(target.found&&move_toward(w,f,target.x,target.y))return;
        }
#endif
        if(founder&&travel) {
            target=find_distant_resource(w,f.x,f.y,water);
            if(!target.found&&secondary_urgent)
                target=find_distant_resource(w,f.x,f.y,!water);
            if(target.found&&move_toward(w,f,target.x,target.y))return;
        }
#ifdef PG_SCARCITY_EXPLORATION_PROBE
        if(travel&&(!founder
#ifdef PG_PHYSICAL_SURFACE_PROBE
                   ||w.surface_rules
#endif
                   )) {
            const auto step=scarcity::explore(w,f);
            if(step.found)move_toward(w,f,step.x,step.y);
        }
#endif
        return;
    }
    // A critically weakened founder rests unless survival requires crawling.
    if(founder_incapacitated(f)) {
#ifdef PG_FATIGUE_PROBE
        fatigue::rest(f);
#endif
        return;
    }
    if(give_care(w,f,dependent,reserve_food)) return;
#ifdef PG_INFANT_CARE_PROBE
    // A willing caregiver with an unmet infant request searches nearby
    // instead of abandoning care for discretionary work or wandering.
    if(dependent&&dependent->action==Action::idle&&urgent_need(*dependent)&&
       f.health>=50&&travel&&distance_between(f,*dependent)<=1) {
        // Bring the dependent to the caregiver before a supply trip.
        if(distance_between(f,*dependent)!=0){
            move_toward(w,f,dependent->x,dependent->y);return;
        }
        const bool water_needed=priority::water_first(*dependent);
        auto target=water_needed?find_resource(w,f,true):seek_food(w,f,reserve_food);
        if(!target.found&&(water_needed?dependent->hunger:dependent->thirst)>=12)
            target=water_needed?seek_food(w,f,reserve_food):find_resource(w,f,true);
        if(target.found&&move_toward(w,f,target.x,target.y)){
            // The dependent follows only if this transport step respects
            // the same sanctuary boundary as ordinary movement.
            (void)transport_dependent(w,*dependent,f);
            return;
        }
#ifdef PG_SCARCITY_EXPLORATION_PROBE
        // No perceived supply: search unfamiliar terrain together.
        const auto step=scarcity::explore(w,f);
        if(step.found&&move_toward(w,f,step.x,step.y))
            (void)transport_dependent(w,*dependent,f);
#endif
        // Without the experimental policy, remain available beside the infant.
        return;
    }
#endif
#ifdef PG_FATIGUE_PROBE
    // A weakened partner's emergency assistance still precedes rest.
    // Rest has its own action, preventing idle-only research, construction
    // and economic transactions from being credited during sleep.
    if(!fatigue::partner_needs_help(w,f)&&fatigue::rest(f)) return;
#endif
    // Reunite founders only after survival and care; never force conception.
    if(founder) {
        const auto& other=w.founders[f.id==1?1:0];
        if(founder_incapacitated(other)&&f.health>=50) {
            if(distance_between(f,other)>1) move_toward(w,f,other.x,other.y);
            return; // Stay near a weakened partner instead of exploring.
        }
        if(distance_between(f,other)>2) {
            if(f.id==2) move_toward(w,f,other.x,other.y);
            return;
        }
    }
#ifdef PG_LAB_FAMILY_WINDOW_EXPERIMENT
    // Reproductive movement is discretionary; needs, caregiving and rest
    // have already consumed their action if necessary.
    if(travel&&annual_family::seek_partner(w,f))return;
#endif
#if defined(PG_LAB_MVP_WIRING_EXPERIMENT) && defined(PG_PORTABLE_SUPPLIES_PROBE)
    // Ready active service keeps the ordinary idle action available for
    // the late military owner. Missing portions use existing collection;
    // if collection fails, ordinary exploration and survival still apply.
    if(portable::prepare_service_ration(w,f,allow_portable_food(w,f,reserve_food))||
       issue_service_ration(w,f,reserve_food))return;
#endif
    // Reserve a free action for productive work instead of random wandering.
    // Survival, care and founder reunion have already had priority.
    if(work(w,f)) return;
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    if(portable::gather(w,f,allow_portable_food(w,f,reserve_food)))return;
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
    if(travel){
        const auto target=resource_memory::prepare(w,f);
        if(target.found&&move_toward(w,f,target.x,target.y))return;
    }
#endif
    constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
    std::array<int,4> candidates{};
    std::size_t count=0;
    for(int i=0;i<4;++i) {
        const int x=f.x+dx[i],y=f.y+dy[i];
        if(land_walkable(w,x,y)) candidates[count++]=i;
    }
    if(count) {
        std::uint32_t roll{};
#ifdef PG_UTILITY_AI_PROBE
        // Pilot only: arbitrate idle vs exploration after existing safety
        // and work policies. The scorer does not perform any world action.
        utility_ai::Choice chosen_action{};
        const auto options=utility_ai::bit(utility_ai::idle)|utility_ai::bit(utility_ai::wander);
        const auto weights=utility_ai::weights(utility_ai::evaluate(f,motivation),options);
        if(utility_ai::select(weights,w.streams[decisions],chosen_action)&&
           chosen_action==utility_ai::wander) {
#else
        w.streams[decisions].bounded(100,roll);
        if(roll<f.personality[0]) {
#endif
            w.streams[decisions].bounded(static_cast<std::uint32_t>(count),roll);
            const auto chosen=candidates[roll];
            move_toward(w,f,int(f.x)+dx[chosen],int(f.y)+dy[chosen]);
        }
    }
}
inline void act_survival(World& w,Citizen& f,Citizen* dependent=nullptr) noexcept {
    act_survival_with_work(w,f,dependent,NoDiscretionaryWork{});
}
namespace detail {
// Shared phases; storage mode supplies its authoritative validator.
template<class Validate,class Work=NoDiscretionaryWork,class Food=NoReserveFood>
inline bool step_survival_checked(World& w,const Validate& validate,const Work& work={},
                                  const Food& reserve_food={},bool protect_watchers=false,
                                  const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    if(w.tick==std::numeric_limits<std::uint64_t>::max()||!validate(w)) return false;
    const SanctuaryMovementScope boundary{w,sanctuary};
    // Apply location-derived abundance before care can accrue or debit needs.
    for(auto& founder:w.founders)
        if(founder_policy::protects_sanctuary_needs(w,founder,sanctuary))
            founder_policy::apply_sanctuary_abundance(founder);
    const auto requests=prepare_care(w,protect_watchers,sanctuary);
#ifdef PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
    // Observe the remaining self-care candidates before serial consumption.
    if(!local_conflict::observation::capture(w,requests,sanctuary))return false;
#endif
#ifdef PG_UTILITY_AI_PROBE
    // One bounded pass before actions; stable slots until mortality.
    const auto motivations=utility_ai::local_contexts(w);
#endif
    auto act=[&](Citizen& c,std::size_t live_index) {
        const auto slot=requests[live_index];
        act_survival_with_work(w,c,slot?&w.descendants[slot-1]:nullptr,work,reserve_food
#ifdef PG_UTILITY_AI_PROBE
                              ,motivations[live_index]
#endif
#ifdef PG_FAMILY_PROVISIONING_PROBE
                              ,life_stage(c,w.tick)==LifeStage::child
#endif
                              );
    };
    if(!protect_watchers) {
        const bool first_protected=founder_policy::protects_sanctuary_needs(
            w,w.founders[0],sanctuary);
        const bool second_protected=founder_policy::protects_sanctuary_needs(
            w,w.founders[1],sanctuary);
        if(!first_protected) act(w.founders[0],0);
        if(!second_protected) act(w.founders[1],1);
        if(!first_protected&&!second_protected) {
            assist_founder(w,w.founders[0],w.founders[1],reserve_food);
            assist_founder(w,w.founders[1],w.founders[0],reserve_food);
        }
    }
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(!founder_policy::protected_citizen(c,w.tick,protect_watchers)&&life_stage(c,w.tick)!=LifeStage::infant) act(c,i+2);
    }
    for(std::size_t i=0;i<w.descendant_count;++i) {
        auto& c=w.descendants[i];
        if(!founder_policy::protected_citizen(c,w.tick,protect_watchers)&&life_stage(c,w.tick)==LifeStage::infant) {
            follow_parent(w,c);
            // The destination, not the start-of-tick position, determines
            // abundance before disease and mortality evaluate this tick.
            if(founder_policy::protects_sanctuary_needs(w,c,sanctuary))
                founder_policy::apply_sanctuary_abundance(c);
        }
    }
    return advance_clock(w);
}
} // namespace detail
inline bool step_survival(World& w) noexcept {
    return detail::step_survival_checked(w,valid_population);
}
} // namespace genesis
