#include "../core/lifecycle.hpp"
#include "../core/mortality.hpp"
#include "../observatory/journal.hpp"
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

struct Delivery {
    std::uint64_t live_seed{};
    std::uint64_t fatal_seed{};
};

static Delivery find_deliveries() {
    Delivery found;
    for (std::uint64_t seed = 1; seed < 8000 && (!found.live_seed || !found.fatal_seed); ++seed) {
        auto world = founded(seed);
        advance_clock(*world);
        deliver(*world, world->founders[0], world->founders[1]);
        if (!valid_population(*world)) continue;
        if (world->archive_count == 1 && world->archive[0].cause == DeathCause::childbirth)
            found.fatal_seed = seed;
        else if (world->descendant_count == 1 && world->archive_count == 0)
            found.live_seed = seed;
    }
    check(found.live_seed && found.fatal_seed, "engine did not produce both birth outcomes");
    return found;
}

static std::size_t count_kind(const Journal& journal, EventCategory category) {
    std::size_t count = 0;
    for (const auto& event : journal.events()) count += event.category == category;
    return count;
}

static const Event* find_kind(const Journal& journal, EventCategory category, const char* kind) {
    for (const auto& event : journal.events()) {
        if (event.category == category && event.kind == kind) return &event;
    }
    return nullptr;
}

int main() {
    try {
        const auto births = find_deliveries();
        {
            auto world = founded(births.live_seed);
            auto journal = Journal::open(bind(births.live_seed), *world);
            check(journal.has_value(), "open at founding");
            check(journal->coverage().continuous_from_founding, "continuous coverage");
            check(journal->events().size() == 2, "two founder records");
            check(count_kind(*journal, EventCategory::pixel_birth) == 0, "no invented births");
            check(count_kind(*journal, EventCategory::catastrophe) == 0, "no invented catastrophe");
            check(journal->census().available && journal->census().zero_living_mortals, "census without apocalypse");
            check(journal->census().founders_alive == 2, "founders observed");
            check(journal->pixels().at(1).display_name == "Aven #1", "founder name");
            check(journal->pixels().at(2).display_name == "Mira #2", "second founder name");
            check(journal->pixels().at(1).name_status == "name_v1", "name version");
            auto rejected = bind(births.live_seed);
            rejected.rules_label.clear();
            check(!Journal::open(rejected, *world), "reject unlabeled world");
            rejected = bind(births.live_seed + 1);
            check(!Journal::open(rejected, *world), "reject seed mismatch");

            world->tick = 10;
            const auto food = world->tiles[0].food;
            const auto next_id = world->next_citizen_id;
            deliver(*world, world->founders[0], world->founders[1]);
            check(valid_population(*world), "live delivery");
            check(world->tiles[0].food == food, "delivery does not need to be rechecked here");
            check(journal->observe_population(*world), "observe birth");
            check(world->next_citizen_id == next_id + 1, "journal left the allocator unchanged");
            check(world->tiles[0].food == food, "observation does not spend resources");
            check(count_kind(*journal, EventCategory::pixel_birth) == 1, "one live birth");
            const auto id = world->descendants[0].id;
            const auto& born = *find_kind(*journal, EventCategory::pixel_birth, "live_birth");
            check(born.subject_id == id && born.tick == 10 && born.birth_tick == 10, "birth attestation");
            check(born.parent1 == 1 && born.parent2 == 2 && born.source == source_descendants, "birth parents");
            check(journal->pixels().at(id).birth_event == born.ordinal, "dossier cites birth");
            check(journal->pixels().at(id).survival == "alive_at_last_observation", "living dossier");
            check(journal->pixels().at(id).display_name.find("#" + std::to_string(id)) != std::string::npos,
                  "mortal name");
            const auto events_after_birth = journal->events().size();
            check(journal->observe_population(*world), "idempotent observation");
            check(journal->events().size() == events_after_birth, "idempotent observation adds nothing");

            update_mortality(*world, NoRecoveryBonus{}, [&](const World&, const Citizen& citizen) noexcept {
                return citizen.id == id;
            });
            check(world->descendant_count == 0 && world->archive_count == 1, "engine archived the death");
            check(journal->observe_population(*world), "observe death");
            check(world->descendant_count == 0, "journal does not resurrect");
            const auto& died = *find_kind(*journal, EventCategory::pixel_death, "old_age");
            check(died.subject_id == id && died.tick == world->tick && died.source == source_archive, "death attestation");
            const auto& remembered = journal->pixels().at(id);
            check(remembered.survival == "deceased" && remembered.death_event == died.ordinal, "death remains");
            check(remembered.death_cause && *remembered.death_cause == static_cast<std::uint8_t>(DeathCause::old_age),
                  "cause preserved");
            check(journal->consistent_with(*world), "journal matches resident world");
            const auto preserved = journal->events().size();
            world->tick = 9;
            check(!journal->observe_population(*world), "reject tick rollback");
            check(journal->events().size() == preserved && journal->pixels().count(id) == 1, "rollback keeps history");
        }
        {
            auto world = founded(births.fatal_seed);
            auto journal = Journal::open(bind(births.fatal_seed), *world);
            check(journal.has_value(), "open before fatal birth");
            advance_clock(*world);
            deliver(*world, world->founders[0], world->founders[1]);
            check(valid_population(*world), "fatal delivery");
            check(journal->observe_population(*world), "observe fatal birth");
            check(count_kind(*journal, EventCategory::pixel_birth) == 0, "fatal birth is not a second event");
            check(count_kind(*journal, EventCategory::pixel_death) == 1, "fatal birth is archived");
            const auto& died = journal->events().back();
            check(died.fatal_at_birth && died.kind == "childbirth" && died.tick == died.birth_tick, "fatal provenance");
            check(journal->pixels().at(died.subject_id).survival == "deceased", "fatal identity remains");
            check(!journal->pixels().at(died.subject_id).history_incomplete, "seen fatal birth is complete");
        }
        {
            auto world = founded(births.live_seed);
            world->tick = 10;
            deliver(*world, world->founders[0], world->founders[1]);
            auto late = Journal::open(bind(births.live_seed), *world);
            check(late.has_value() && !late->coverage().continuous_from_founding, "late attachment");
            check(!late->gaps().empty() && late->gaps().front().code == "attached_after_founding", "attachment gap");
            check(count_kind(*late, EventCategory::pixel_birth) == 0, "late attachment invents no birth");
            const auto id = world->descendants[0].id;
            check(late->pixels().at(id).history_incomplete && late->pixels().at(id).birth_tick == 10, "state kept");
            check(late->pixels().at(id).name_status == "unavailable" && late->pixels().at(id).display_name.empty(),
                  "incomplete genealogy is unnamed");
        }
        {
            auto world = founded(births.live_seed);
            auto journal = Journal::open(bind(births.live_seed), *world);
            world->tick = 10;
            deliver(*world, world->founders[0], world->founders[1]);
            world->tick = 20;
            check(journal->observe_population(*world), "skipped-tick observation");
            check(count_kind(*journal, EventCategory::pixel_birth) == 0, "missed birth is not backdated");
            bool interval = false;
            bool unseen = false;
            for (const auto& gap : journal->gaps()) {
                interval = interval || gap.code == "observation_interval";
                unseen = unseen || gap.code == "birth_not_observed";
            }
            check(interval && unseen, "skipped ticks stay explicit");
            check(journal->pixels().at(world->descendants[0].id).birth_event == std::nullopt, "no birth ordinal");
        }
        {
            auto world = founded(43);
            auto journal = Journal::open(bind(43), *world);
            world->tick = 1;
            check(journal->observe_population(*world), "reach first research tick");
            discovery::State research;
            discovery::Event discovered{};
            for (int step = 0; step < 500 && discovered.kind != discovery::EventKind::discovered; ++step) {
                if (world->tick != journal->cursor_tick()) check(journal->observe_population(*world), "follow tick");
                const auto emitted = discovery::advance(*world, research, 1);
                const auto attempts = research.attempts;
                const auto food = world->tiles[0].food;
                check(journal->record_technology(*world, emitted), "record emitted research");
                check(world->tiles[0].food == food && research.attempts == attempts, "recorder does not research");
                if (emitted.kind == discovery::EventKind::none) {
                    check(journal->events().back().category != EventCategory::technology ||
                              journal->events().back().tick != world->tick,
                          "empty research is not an event");
                } else {
                    const auto& row = journal->events().back();
                    check(row.category == EventCategory::technology && row.kind == technology_kind_name(emitted.kind),
                          "technology kind");
                    check(row.subject_id == emitted.founder && row.technology_index == emitted.tech, "technology actor");
                    check(row.technology_name == discovery::rules[emitted.tech].name, "catalog name");
                    check(row.unsupported.size() == technology_unsupported.size(), "level and costs withheld");
                    check(journal->record_technology(*world, emitted), "idempotent technology");
                }
                if (emitted.kind == discovery::EventKind::discovered) discovered = emitted;
                else advance_clock(*world);
            }
            check(discovered.kind == discovery::EventKind::discovered, "engine emitted a discovery");
            const auto recorded = journal->events().size();
            auto conflict = discovered;
            conflict.founder = discovered.founder == 1 ? 2 : 1;
            check(!journal->record_technology(*world, conflict), "conflicting discovery rejected");
            check(journal->events().size() == recorded, "conflict writes nothing");
            auto invalid = discovered;
            invalid.tech = 250;
            invalid.kind = discovery::EventKind::started;
            check(!journal->record_technology(*world, invalid), "unknown technology rejected");
            check(journal->events().size() == recorded, "invalid technology writes nothing");

        }
        {
            auto world = founded(42);
            auto journal = Journal::open(bind(42), *world);
            world->tick = 1;
            check(journal->observe_population(*world), "construction clock");
            discovery::State knowledge;
            construction::State sites;
            const auto blocked = construction::advance(*world, knowledge, sites);
            check(blocked.kind == construction::EventKind::none, "construction requires knowledge");
            const auto before = journal->events().size();
            check(journal->record_construction(*world, blocked), "empty construction is not an event");
            check(journal->events().size() == before, "none adds no construction row");
            knowledge.known[0] = discovery::tech_bit(discovery::fire);
            const auto started = construction::advance(*world, knowledge, sites);
            check(started.kind == construction::EventKind::started, "engine started a building");
            const auto stock = world->tiles[started.tile].wood;
            check(journal->record_construction(*world, started), "record construction start");
            check(world->tiles[started.tile].wood == stock, "recorder does not build");
            const auto& row = journal->events().back();
            check(row.category == EventCategory::construction && row.subject_id == started.builder, "builder");
            check(row.kind == "started" && row.building_name == construction::blueprints[started.type].name, "blueprint");
            check(row.tile == started.tile && row.source == source_construction, "construction provenance");
            check(journal->record_construction(*world, started), "idempotent construction");
            construction::Event finished{};
            for (int step = 0; step < 20; ++step) {
                advance_clock(*world);
                check(journal->observe_population(*world), "construction progress");
                finished = construction::advance(*world, knowledge, sites);
                check(journal->record_construction(*world, finished), "record construction progress");
            }
            check(finished.kind == construction::EventKind::completed, "engine completed the building");
            check(journal->events().back().kind == "completed" &&
                      journal->events().back().subject_id == finished.builder,
                  "completion attestation");
        }
        {
            constexpr std::uint64_t seed = 43;
            exceptional::Event preview{};
            std::uint64_t year = 0;
            for (std::uint64_t candidate = 1; candidate < 100000 && !year; ++candidate) {
                preview = exceptional::propose(seed, candidate);
                if (preview.kind != exceptional::Kind::none) year = candidate;
            }
            check(year, "engine proposed a fall");
            auto world = founded(seed);
            auto journal = Journal::open(bind(seed), *world);
            world->tick = year * ticks_per_year;
            check(journal->observe_population(*world), "observe fall year");
            exceptional::State falls;
            falls.evaluated_year = year - 1;
            exceptional::Event emitted{};
            check(exceptional::advance(*world, falls, emitted), "engine resolved the fall");
            check(emitted.kind != exceptional::Kind::none && emitted.tick == world->tick, "fall tick");
            const auto food = world->tiles[emitted.tile].food;
            const auto before = count_kind(*journal, EventCategory::catastrophe);
            check(journal->record_catastrophe(*world, emitted), "record emitted fall");
            check(world->tiles[emitted.tile].food == food, "recorder does not apply damage");
            check(count_kind(*journal, EventCategory::catastrophe) == before + 1, "one fall");
            const auto& row = journal->events().back();
            check(row.kind == fall_kind_name(emitted.kind) && row.source == source_exceptional, "fall kind");
            check(row.tile == emitted.tile && row.delivered == emitted.delivered, "fall material");
            check(row.food_lost == emitted.food_lost && row.wood_lost == emitted.wood_lost, "fall losses");
            check(row.x == emitted.tile % width && row.y == emitted.tile / width, "fall coordinates");
            check(row.unsupported.size() == catastrophe_unsupported.size(), "casualties withheld");
            for (const char* missing : catastrophe_unsupported) {
                bool listed = false;
                for (const char* have : row.unsupported) listed = listed || std::string(have) == missing;
                check(listed, missing);
            }
            check(journal->record_catastrophe(*world, emitted), "idempotent fall");
            check(count_kind(*journal, EventCategory::catastrophe) == before + 1, "fall not duplicated");
            exceptional::Event empty{};
            check(journal->record_catastrophe(*world, empty), "no fall is not an event");
            auto stale = emitted;
            stale.tick = emitted.tick + 1;
            check(!journal->record_catastrophe(*world, stale), "stale fall rejected");
            check(journal->census().zero_living_mortals, "empty mortal census");
            check(count_kind(*journal, EventCategory::catastrophe) == 1, "census did not become an apocalypse");
            for (const auto& event : journal->events()) {
                check(event.kind.find("apocalypse") == std::string::npos, "no apocalypse event");
                check(event.category != EventCategory::catastrophe || event.food_lost.has_value(), "loss present");
            }
        }
        std::cout << "PASS: technology, construction, catastrophe and Pixel history follow emitted events\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
