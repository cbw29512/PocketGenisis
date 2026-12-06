#pragma once
#include "garden_runtime_state.hpp"

namespace genesis::garden {
inline bool register_newborns(World& world,State& state) noexcept {
    if(state.next_birth_id>world.next_citizen_id)return false;
    while(state.next_birth_id<world.next_citizen_id) {
        const auto id=state.next_birth_id++;
        const auto* child=find_mortal(world,id);
        if(!child||child->parent1!=1||child->parent2!=2)continue;
        if(state.pending_count>=state.pending.size()||
           child->birth_tick>UINT64_MAX-adulthood_age_ticks)return false;
        state.pending[state.pending_count++]={id,child->birth_tick+adulthood_age_ticks};
    }
    return true;
}
inline bool depart_due_children(World& world,State& state) noexcept {
    for(std::size_t i=0;i<state.pending_count;) {
        const auto pending=state.pending[i];
        if(pending.adulthood_tick>world.tick){++i;continue;}
        auto* child=find_mortal(world,pending.id);
        if(!child||life_stage(*child,world.tick)<LifeStage::adult)return false;
        if(founder_policy::contains(state.sanctuary,child->x,child->y)) {
            bool moved=false;
            for(unsigned d=0;d<4&&!moved;++d) {
                const int x=int(child->x)+exit_dx[d],y=int(child->y)+exit_dy[d];
                if(!land_walkable(world,x,y))continue;
                moved=move_toward(world,*child,x,y);
            }
            if(!moved||founder_policy::contains(state.sanctuary,child->x,child->y))
                return false;
        }
        for(std::size_t j=i+1;j<state.pending_count;++j)
            state.pending[j-1]=state.pending[j];
        state.pending[--state.pending_count]={};
    }
    return true;
}

// Founding and replenishment target twenty viable mortals, including minors
// who can mature. One active Founder gestation reserves the next birth;
// existing pregnancies must finish before another can be scheduled.
inline void update_phase(const World& world,State& state) noexcept {
    const auto candidates=founder_policy::reproductive_candidates(
        world,observing_descendants);
    if(state.sanctuary.phase==founder_policy::Phase::founding&&
       candidates>=observing_descendants)
        state.sanctuary.phase=founder_policy::Phase::observing;
    if(state.sanctuary.phase==founder_policy::Phase::observing&&
       candidates<observing_descendants)
        state.sanctuary.phase=founder_policy::Phase::repopulating;
    else if(state.sanctuary.phase==founder_policy::Phase::repopulating&&
            candidates>=observing_descendants)
        state.sanctuary.phase=founder_policy::Phase::observing;
}
// Count gestations only as future deliveries, not as living descendants.
inline bool needs_replenishment(const World& world) noexcept {
    const auto candidates=founder_policy::reproductive_candidates(world,observing_descendants);
    return candidates<observing_descendants&&
           world.pregnancy_count<observing_descendants-candidates;
}
template<class Validate=decltype(&valid_population)>
inline bool complete_integrated_tick(World& world,State& state,
                                     [[maybe_unused]] const Validate& validate=valid_population) noexcept {
    if(!valid_geometry(world,state)||world.descendant_count>world.descendants.size()||
       state.pending_count>state.pending.size()||
       state.next_birth_id>world.next_citizen_id||
       state.archive_count_seen>world.archive_count)return false;
    for(const auto& founder:world.founders)
        if(!founder_policy::contains(state.sanctuary,founder.x,founder.y))return false;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    if(state.pending_count||state.sanctuary.phase!=founder_policy::Phase::observing)return false;
    if(!world.descendant_count){
        if(!create_generation(world,state,validate))return false;
    }else{
        state.next_birth_id=world.next_citizen_id;
        state.archive_count_seen=static_cast<std::uint32_t>(world.archive_count);
    }
    return valid_before_tick(world,state);
#else
    const auto previous_birth_id=state.next_birth_id;
    const auto previous_archive_count=state.archive_count_seen;
    if(!register_newborns(world,state)||!depart_due_children(world,state))return false;
    const bool census=previous_birth_id!=world.next_citizen_id||
        previous_archive_count!=world.archive_count||world.tick%ticks_per_year==0;
    state.archive_count_seen=static_cast<std::uint32_t>(world.archive_count);
    if(census)update_phase(world,state);
    if(state.sanctuary.phase!=founder_policy::Phase::observing&&world.tick%600==0) {
        // Existing mortal pregnancies may satisfy the remaining shortfall.
        // Count only scheduled deliveries, never manufacture a living Pixel.
        if(!needs_replenishment(world))return valid_before_tick(world,state);
        const auto result=schedule_founder_gestation(world,state.sanctuary);
        if(result!=ScheduleResult::scheduled&&result!=ScheduleResult::busy)return false;
    }
    return valid_before_tick(world,state);
#endif
}
} // namespace genesis::garden
