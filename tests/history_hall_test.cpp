#include "../core/lifecycle.hpp"
#include "../core/mortality.hpp"
#include "../observatory/hall.hpp"
#include "../tools/lab_hall.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observatory;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static WorldBinding bind(std::uint64_t seed) {
    return {"11111111-1111-4111-8111-111111111111", seed, "host-lab", WorldKind::experimental};
}

static std::unique_ptr<World> founded(std::uint64_t seed) {
    auto world = std::make_unique<World>();
    initialize(*world, seed);
    check(valid_population(*world), "initialized world");
    return world;
}

static const HallEntry* find_row(const HallResult& result, const char* category) {
    for (const auto& entry : result.entries) {
        if (entry.category == category) return &entry;
    }
    return nullptr;
}

int main() {
    try {
        std::uint64_t family_seed = 0;
        for (std::uint64_t seed = 1; seed < 8000 && !family_seed; ++seed) {
            auto world = founded(seed);
            world->tick = 10;
            deliver(*world, world->founders[0], world->founders[1]);
            deliver(*world, world->founders[0], world->founders[1]);
            if (valid_population(*world) && world->descendant_count == 2 && world->archive_count == 0)
                family_seed = seed;
        }
        check(family_seed, "engine did not deliver two living mortals");
        auto world = founded(family_seed);
        auto journal = Journal::open(bind(family_seed), *world);
        check(journal.has_value(), "open family");
        world->tick = 10;
        deliver(*world, world->founders[0], world->founders[1]);
        deliver(*world, world->founders[0], world->founders[1]);
        check(journal->observe_population(*world), "observe siblings");
        const auto older = world->descendants[0].id;
        const auto younger = world->descendants[1].id;
        check(older < younger, "birth order");
        world->tick = 50;
        check(journal->observe_population(*world), "observe ages");
        auto ranked = hall(*journal, world.get(), nullptr);
        check(ranked.ok && !ranked.all_time, "hall view");
        check(ranked.history_scope == std::string(scope_continuous), "not an all-time scope");
        check(ranked.unavailable.size() == 1 && ranked.unavailable[0].category == "pixel_of_year",
              "pixel of the year is not scored");
        check(ranked.unavailable[0].reason == pixel_of_year_blocker, "ranking blocker");
        check(!find_row(ranked, "first_discovery"), "no invented discovery");
        check(!find_row(ranked, "longest_completed_lifespan"), "no invented lifespan");
        const auto* living = find_row(ranked, "oldest_living_mortal");
        check(living && living->pixel_id == older && living->age_ticks == 40 && living->event_tick == 50,
              "equal age selects the lower id");
        check(living->evidence_source == source_descendants && !living->evidence_ordinal, "living evidence");
        check(!living->display_name.empty(), "named living mortal");
        lab::hall::Record legacy{};
        lab::hall::consider(legacy, world->founders[0], world->tick);
        lab::hall::consider(legacy, world->descendants[1], world->tick);
        lab::hall::consider(legacy, world->descendants[0], world->tick);
        check(legacy.id == living->pixel_id && legacy.age == *living->age_ticks, "matches existing hall rule");

        world->tick = 110;
        update_mortality(*world, NoRecoveryBonus{}, [](const World&, const Citizen&) noexcept { return true; });
        check(world->descendant_count == 0 && world->archive_count == 2, "both deaths archived");
        check(journal->observe_population(*world), "observe deaths");
        ranked = hall(*journal, world.get(), nullptr);
        check(ranked.ok, "hall after death");
        check(!find_row(ranked, "oldest_living_mortal"), "nobody living is absent, not zero");
        const auto* lifespan = find_row(ranked, "longest_completed_lifespan");
        check(lifespan && lifespan->pixel_id == older && lifespan->age_ticks == 100, "completed tie");
        check(lifespan->evidence_ordinal && lifespan->evidence_source == source_archive, "death evidence");
        check(journal->pixels().at(older).survival == "deceased", "dead pixel remains");
        check(lifespan->event_tick == 110, "death tick");

        auto drifted = std::make_unique<World>(*world);
        drifted->tick = 111;
        auto refused = hall(*journal, drifted.get(), nullptr);
        check(!refused.ok && refused.entries.empty() && !refused.unavailable.empty(), "stale world adds no rows");

        {
            auto research_world = founded(43);
            auto research_journal = Journal::open(bind(43), *research_world);
            research_world->tick = 1;
            check(research_journal->observe_population(*research_world), "research clock");
            discovery::State research;
            discovery::Event discovered{};
            for (int step = 0; step < 500 && discovered.kind != discovery::EventKind::discovered; ++step) {
                if (research_world->tick != research_journal->cursor_tick())
                    check(research_journal->observe_population(*research_world), "follow research");
                discovered = discovery::advance(*research_world, research, 1);
                check(research_journal->record_technology(*research_world, discovered), "record discovery");
                if (discovered.kind != discovery::EventKind::discovered) {
                    discovered = {};
                    advance_clock(*research_world);
                }
            }
            check(discovered.kind == discovery::EventKind::discovered, "engine discovery");
            auto fame = hall(*research_journal, research_world.get(), &research);
            check(fame.ok, "discovery hall");
            const auto* row = find_row(fame, "first_discovery");
            check(row && row->pixel_id == discovered.founder && row->event_tick == research_world->tick,
                  "discoverer");
            check(!row->age_ticks && row->achievement == discovery::rules[discovered.tech].name, "discovery age blank");
            check(row->evidence_ordinal && row->evidence_source == source_discovery, "discovery evidence");
            int discovery_rows = 0;
            for (const auto& entry : fame.entries) discovery_rows += entry.category == "first_discovery";
            check(discovery_rows == 1, "one row per discovered technology");
            auto without_world = hall(*research_journal, nullptr, &research);
            check(without_world.ok && find_row(without_world, "first_discovery"), "discovery stands without census");
            bool oldest_unavailable = false;
            for (const auto& missing : without_world.unavailable)
                oldest_unavailable = oldest_unavailable || missing.category == "oldest_living_mortal";
            check(oldest_unavailable, "living rank needs a world");
            auto mismatched = research;
            mismatched.first[discovered.tech].founder = discovered.founder == 1 ? 2 : 1;
            auto conflict = hall(*research_journal, research_world.get(), &mismatched);
            check(!conflict.ok && conflict.entries.empty(), "state mismatch fails closed");
            check(conflict.unavailable[0].category == "pixel_of_year", "failure still does not invent a score");
        }
        std::cout << "PASS: Hall of Fame uses attested records, ties, and no Pixel of the Year score\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
