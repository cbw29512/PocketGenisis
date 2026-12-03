#pragma once
// Experimental host-side bridge. Call only after a successful simulation step.
// Never advances, restores or mutates the authoritative world.
// Select the integrated profile before any header defines Citizen.
#include "../core/integrated_world.hpp"
#include "journal.hpp"
#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>
namespace genesis::observatory {
enum class CaptureResult {
    captured, simulation_not_ready, nonconsecutive_tick, population_rejected,
    technology_rejected, construction_rejected, catastrophe_rejected, exception
};
inline CaptureResult capture_completed_tick(Journal& journal,
                                            const integrated::Simulation& sim) {
    if (!sim.ready()) return CaptureResult::simulation_not_ready;
    const auto& world = sim.state().world;
    const auto& obs = sim.observation();
    if (journal.cursor_tick() == std::numeric_limits<std::uint64_t>::max() ||
        world.tick != journal.cursor_tick() + 1)
        return CaptureResult::nonconsecutive_tick;
    try {
        // Publish only a complete tick. Copying the journal is deliberately
        // restricted to this host prototype, not the bounded-memory device.
        Journal staged = journal;
        if (!staged.observe_population(world)) return CaptureResult::population_rejected;
        if (!staged.record_technology(world, obs.discovery_event))
            return CaptureResult::technology_rejected;
        if (!staged.record_construction(world, obs.construction_event))
            return CaptureResult::construction_rejected;
#ifdef PG_EXCEPTIONAL_FALL_PROBE
        if (!staged.record_catastrophe(world, obs.fall))
            return CaptureResult::catastrophe_rejected;
#endif
        static_assert(std::is_nothrow_move_assignable<Journal>::value,
                      "Publishing a staged tick must not throw");
        journal = std::move(staged);
        return CaptureResult::captured;
    } catch (const std::exception& error) {
        std::cerr << "History capture failed at tick " << world.tick
                  << ": " << error.what() << '\n';
        return CaptureResult::exception;
    }
}
} // namespace genesis::observatory
