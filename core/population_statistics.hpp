#pragma once
#include "population.hpp"

namespace genesis {
struct PopulationStatistics {
    std::array<std::size_t,5> stages{};
    std::array<std::size_t,6> causes{};
    std::size_t living{},deaths{},issued{},pregnancies{};
    std::uint64_t oldest_living_ticks{},longest_completed_ticks{};
};

// Resident-history profile only: do not claim all-time coverage after retirement.
inline bool population_statistics(const World& w,PopulationStatistics& out) noexcept {
    if(!valid_population(w))return false;
    PopulationStatistics s{};
    s.living=w.descendant_count;
    s.deaths=w.archive_count;
    s.issued=w.next_citizen_id-3;
    s.pregnancies=w.pregnancy_count;
    for(std::size_t i=0;i<w.descendant_count;++i) {
        const auto& c=w.descendants[i];
        ++s.stages[static_cast<unsigned>(life_stage(c,w.tick))];
        s.oldest_living_ticks=std::max(s.oldest_living_ticks,biological_age_ticks(c,w.tick));
    }
    for(std::size_t i=0;i<w.archive_count;++i) {
        const auto& d=w.archive[i];
        const auto cause=static_cast<unsigned>(d.cause);
        if(cause<1||cause>s.causes.size())return false;
        ++s.causes[cause-1];
        s.longest_completed_ticks=std::max(s.longest_completed_ticks,
            biological_age_ticks(d.citizen,d.death_tick));
    }
    if(s.issued!=s.living+s.deaths)return false;
    out=s;
    return true;
}
}
