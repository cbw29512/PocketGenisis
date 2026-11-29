#pragma once
#include "../core/integrated_world.hpp"
#include "replay_lineage.hpp"
#include <memory>

namespace genesis::storage {
// Closed, bounded host/device-adapter replay candidate. The index is verified
// at both boundaries, and only the bounded resident lineage cache is used
// per tick. No storage transaction or checkpoint migration is implied.
template<class Index>
inline std::unique_ptr<integrated::Simulation> replay_integrated(
    const integrated::State& origin,const integrated::Observation& observation,
    const Index& history,std::uint64_t ticks,std::uint64_t cadence) {
    if(!ticks||ticks>600||!cadence||
       ticks>std::numeric_limits<std::uint64_t>::max()-origin.world.tick)
        throw std::runtime_error("invalid integrated replay window");
    const auto boundary=[&](const World& w){return valid_history_view(w,history);};
    if(!integrated::valid_with_population(origin,boundary))
        throw std::runtime_error("invalid integrated replay origin");
    const auto cache=ReplayLineage::build(origin.world,history);
    auto candidate=std::make_unique<integrated::Simulation>();
    if(!candidate->restore_with_population(origin,observation,boundary))
        throw std::runtime_error("integrated restore rejected");
    const auto resident=[&](const World& w) noexcept {return cache.valid(w);};
    for(std::uint64_t i=0;i<ticks;++i)
        if(!candidate->step_with_population(cadence,resident))
            throw std::runtime_error("integrated replay step rejected");
    if(!integrated::valid_with_population(candidate->state(),boundary))
        throw std::runtime_error("integrated replay boundary rejected");
    return candidate;
}
}
