#pragma once
#include "founder_policy.hpp"
#include "population.hpp"

namespace genesis::garden {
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
    w.pregnancies[w.pregnancy_count++]={1,2,w.tick+gestation_ticks};
    return ScheduleResult::scheduled;
}
}
