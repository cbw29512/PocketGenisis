#pragma once
#include "lab_full_statistics_capture_detail.hpp"

namespace genesis::lab::full_engine {
inline YearRow capture(const integrated::State& state,std::uint64_t requested,std::uint64_t year,
                       std::uint64_t peak,std::uint64_t cadence,const char* status,
                       std::uint64_t active_max=0,std::uint64_t active_sum=0,
                       std::uint64_t fresh_deposited=0,std::uint64_t dried_completed=0,
                       std::uint64_t fresh_spoiled=0,std::uint64_t dried_spoiled=0,
                       const HistorySummary* history=nullptr) {
    YearRow row{};
    row.requested_seed=requested;row.accepted_seed=state.world.seed;
    row.admission_attempts=state.founding.attempts;row.year=year;
    row.tick=state.world.tick;row.cadence=cadence;row.peak=peak;
    capture_population(state,row,history);
    capture_research(state,row,active_max,active_sum);
    capture_economy(state,row,year,fresh_deposited,dried_completed,fresh_spoiled,dried_spoiled);
    row.status=status;
    return row;
}
}
