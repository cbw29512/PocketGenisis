#pragma once
#include "founder_policy.hpp"
#include "population.hpp"

namespace genesis::garden {
// Explicit new-world creation only. Reject invalid geometry before mutation.
// Legacy founder fields remain until the Watcher state/validator is qualified.
inline bool initialize_garden_world(World& w,std::uint64_t seed,
                                    const founder_policy::Sanctuary& s) noexcept {
    if(!founder_policy::valid(s)||s.x!=0||s.y!=0||
       s.phase!=founder_policy::Phase::founding) return false;
    initialize(w,seed);
    // Sanctuary protection is not a source of extractable mortal resources.
    for(unsigned y=s.y;y<unsigned(s.y)+s.rows;++y)
        for(unsigned x=s.x;x<unsigned(s.x)+s.columns;++x)
            w.tiles[std::size_t(y)*width+x]=Tile{};
    w.founders[0].x=s.x;w.founders[0].y=s.y;
    w.founders[1].x=s.x+(s.columns>1?1:0);w.founders[1].y=s.y;
    return true;
}

// Caller supplies the approved phase; this primitive never selects a
// population target, resets history, or silently starts a new world.
enum class ScheduleResult { scheduled, invalid, observing, busy, capacity, off_cadence };
inline ScheduleResult schedule_founder_gestation(
    World& w,const founder_policy::Sanctuary& s) noexcept {
    if(!founder_policy::valid(s)||!valid_population(w))
        return ScheduleResult::invalid;
    if(s.phase==founder_policy::Phase::observing)
        return ScheduleResult::observing;
    for(const auto& f:w.founders)
        if(!founder_policy::contains(s,f.x,f.y))
            return ScheduleResult::invalid;
    if(w.tick%600) return ScheduleResult::off_cadence;
    for(std::size_t i=0;i<w.pregnancy_count;++i)
        if(w.pregnancies[i].parent1==1) return ScheduleResult::busy;
    if(w.pregnancy_count>=pregnancy_capacity||
       w.descendant_count+w.pregnancy_count>=descendant_capacity||
       w.descendant_count+w.archive_count+w.pregnancy_count>=history_capacity||
       w.pregnancy_count>=std::numeric_limits<std::uint64_t>::max()-w.next_citizen_id||
       w.tick>std::numeric_limits<std::uint64_t>::max()-gestation_ticks)
        return ScheduleResult::capacity;
    // Insert by due tick and parent identity, preserving the same ordering
    // required by lifecycle resolution even when mortal pregnancies exist.
    const auto due=w.tick+gestation_ticks;
    std::size_t pos=w.pregnancy_count;
    while(pos>0) {
        const auto& previous=w.pregnancies[pos-1];
        // Watcher parent ID 1 precedes every valid mortal pair on ties.
        if(previous.due_tick<due)
            break;
        w.pregnancies[pos]=previous;
        --pos;
    }
    w.pregnancies[pos]={1,2,due};
    ++w.pregnancy_count;
    return ScheduleResult::scheduled;
}
}
