#include "../core/lifecycle.hpp"
#include "../core/mortality.hpp"
#include "../observatory/export.hpp"
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::observatory;

static void check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

static std::string slice_object(const std::string& json, const char* key) {
    const auto at = json.find(std::string("\"") + key + "\":{");
    if (at == std::string::npos) throw std::runtime_error(key);
    int depth = 0;
    for (std::size_t i = json.find('{', at); i < json.size(); ++i) {
        if (json[i] == '{') ++depth;
        else if (json[i] == '}' && --depth == 0) return json.substr(at, i - at + 1);
    }
    throw std::runtime_error("unclosed object");
}

int main() {
    try {
        auto world = std::make_unique<World>();
        initialize(*world, 43);
        check(valid_population(*world), "world");
        WorldBinding binding{"11111111-1111-4111-8111-111111111111", 43, "host-lab", WorldKind::experimental};
        auto journal = Journal::open(binding, *world);
        check(journal.has_value(), "open");
        world->tick = 1;
        check(journal->observe_population(*world), "clock");
        discovery::State research;
        discovery::Event discovered{};
        for (int step = 0; step < 500 && discovered.kind != discovery::EventKind::discovered; ++step) {
            if (world->tick != journal->cursor_tick()) check(journal->observe_population(*world), "follow");
            const auto emitted = discovery::advance(*world, research, 1);
            check(journal->record_technology(*world, emitted), "record research");
            if (emitted.kind == discovery::EventKind::discovered) discovered = emitted;
            else advance_clock(*world);
        }
        check(discovered.kind == discovery::EventKind::discovered, "discovery");
        const auto birth_tick = world->tick;
        deliver(*world, world->founders[0], world->founders[1]);
        check(valid_population(*world), "delivery");
        check(journal->observe_population(*world), "observe delivery");
        if (world->descendant_count) {
            const auto id = world->descendants[0].id;
            world->tick = birth_tick + 100;
            update_mortality(*world, NoRecoveryBonus{}, [&](const World&, const Citizen& citizen) noexcept {
                return citizen.id == id;
            });
            check(journal->observe_population(*world), "observe death");
        }
        std::uint64_t year = world->tick / ticks_per_year + 1;
        exceptional::Event preview{};
        for (; year < 100000; ++year) {
            preview = exceptional::propose(43, year);
            if (preview.kind != exceptional::Kind::none) break;
        }
        check(year < 100000, "fall year");
        world->tick = year * ticks_per_year;
        check(journal->observe_population(*world), "fall clock");
        exceptional::State falls;
        falls.evaluated_year = year - 1;
        exceptional::Event fall{};
        check(exceptional::advance(*world, falls, fall), "fall advance");
        const auto food = world->tiles[fall.tile].food;
        check(journal->record_catastrophe(*world, fall), "record fall");
        check(world->tiles[fall.tile].food == food, "export path did not damage the world");
        auto ranked = hall(*journal, world.get(), &research);
        check(ranked.ok, "hall");
        const auto before = world->next_citizen_id;
        auto encoded = to_json(*journal, ranked);
        check(encoded.has_value(), "json");
        check(world->next_citizen_id == before && world->seed == 43, "encoding is read-only");
        const auto& json = *encoded;
        check(json.front() == '{' && json.back() == '}', "one object");
        check(json.find("\"schema_version\":1") != std::string::npos, "version");
        check(json.find("\"schema_id\":\"pocketgenesis.history.v1\"") != std::string::npos, "id");
        check(json.find("\"world_kind\":\"experimental\"") != std::string::npos, "experimental");
        check(json.find("\"ticks_per_year\":\"43200\"") != std::string::npos, "calendar");
        check(json.find("\"all_time\":true") == std::string::npos, "no all-time claim");
        check(json.find("\"status\":\"not_emitted_by_engine\"") != std::string::npos, "apocalypse status");
        check(json.find(apocalypse_blocker) != std::string::npos, "apocalypse blocker");
        check(json.find("\"pixel_of_year\"") != std::string::npos, "unscored category");
        check(json.find("\"kind\":\"discovered\"") != std::string::npos, "discovery exported");
        check(json.find(std::string("\"technology_name\":\"") + discovery::rules[discovered.tech].name + "\"") !=
                  std::string::npos,
              "catalog name");
        check(json.find("\"technology_level\"") == std::string::npos, "no invented level");
        check(json.find(std::string("\"food_lost\":\"") + std::to_string(fall.food_lost) + "\"") != std::string::npos,
              "emitted food loss");
        check(json.find("\"catastrophe_casualties\"") != std::string::npos, "casualties withheld by name");
        check(json.find("\"survival\":\"deceased\"") != std::string::npos, "dead pixel remains");
        for (const char* gap : engine_gaps) check(json.find(gap) != std::string::npos, gap);
        const auto apocalypse = slice_object(json, "apocalypse");
        check(apocalypse.find("living_mortals") == std::string::npos, "apocalypse has no population count");
        check(apocalypse.find("food_lost") == std::string::npos, "apocalypse has no damage count");
        check(apocalypse.find("event_count") == std::string::npos, "apocalypse has no event count");
        const auto census = slice_object(json, "census");
        check(census.find("\"classification\":\"census\"") != std::string::npos, "census label");
        std::ofstream out("/tmp/pocketgenesis-history.json");
        out << json << '\n';
        check(static_cast<bool>(out), "write export");
        std::cout << "PASS: read-only archive JSON preserves emitted history and withholds apocalypse counts\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
