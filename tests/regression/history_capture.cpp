#include "../../observatory/capture_tick.hpp"
#include "../../observatory/hall.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observatory;
static void check(bool ok, const char* why) {
    if (!ok) throw std::runtime_error(why);
}
int main() {
    try {
        auto sim = std::make_unique<integrated::Simulation>();
        check(sim->create(42), "admit real integrated world");
        auto journal = Journal::open({"11111111-1111-4111-8111-111111111111",
            sim->state().world.seed, "experimental-host-capture",
            WorldKind::experimental}, sim->state().world);
        check(journal.has_value(), "attach at founding");
        check(capture_completed_tick(*journal, *sim) == CaptureResult::nonconsecutive_tick,
              "refuse capture without completed tick");
        unsigned tech = 0, builds = 0;
        for (unsigned n = 0; n < 3600; ++n) {
            // Public step delegates to world_step after WP01 integration.
            check(sim->step(60), "real integrated tick");
            const auto& world = sim->state().world;
            const auto& obs = sim->observation();
            tech += obs.discovery_event.kind != discovery::EventKind::none;
            builds += obs.construction_event.kind != construction::EventKind::none;
            const auto rng = world.streams;
            check(capture_completed_tick(*journal, *sim) == CaptureResult::captured,
                  "capture actual observation");
            check(world.tick == n + 1 && journal->cursor_tick() == world.tick,
                  "exactly one tick observed");
            for (unsigned i = 0; i < stream_count; ++i)
                check(world.streams[i].state == rng[i].state, "observer preserves RNG");
            const auto count = journal->events().size();
            check(capture_completed_tick(*journal, *sim) == CaptureResult::nonconsecutive_tick &&
                  journal->events().size() == count, "duplicate capture changes nothing");
        }
        unsigned seen_tech = 0, seen_builds = 0;
        for (const auto& event : journal->events()) {
            seen_tech += event.category == EventCategory::technology;
            seen_builds += event.category == EventCategory::construction;
        }
        check(tech > 0 && tech == seen_tech && builds == seen_builds,
              "journal matches actual emitted events");
        check(journal->consistent_with(sim->state().world), "population matches engine");
        check(hall(*journal, &sim->state().world, &sim->state().knowledge).ok,
              "first discoveries reconcile with actual engine state");
        check(sim->step(60) && sim->step(60), "advance without observing");
        const auto prior = journal->cursor_tick();
        check(capture_completed_tick(*journal, *sim) == CaptureResult::nonconsecutive_tick &&
              journal->cursor_tick() == prior, "missing tick cannot be silently certified");
        std::cout << "PASS integrated host capture: technology=" << tech
                  << " construction=" << builds << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL integrated host capture: " << error.what() << '\n';
        return 1;
    }
}
