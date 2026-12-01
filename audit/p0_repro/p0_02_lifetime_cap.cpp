// P0-2 (audit D2): device profile caps LIFETIME population at 512 records.
// core/world.hpp:134-139 (history_capacity=512), core/lifecycle.hpp:43 and
// core/population.hpp:150-152 (next_citizen_id == living+dead+3) make dead
// history consume birth capacity. Firmware never retires history to SD.
// Fixture: default persistable profile; 10 living healthy adults (5 pairs) and
// a dead archive that fills the remaining record budget. One year of
// opportunities. Fixed engine: history is retired/segmented and births continue.
#include "integrated_profile.hpp"
#include "lifecycle.hpp"
#include "common.hpp"
#include <memory>
using namespace genesis;
int main() {
    auto w = std::make_unique<World>();
    initialize(*w, 21);
    w->tick = 300 * ticks_per_year;
    for (auto& t : w->tiles) { t.food = 200; t.water = 200; }
    w->founders[0].x = 0; w->founders[0].y = 0; w->founders[1].x = 99; w->founders[1].y = 59;
    // Dead ancestors: consume the record budget exactly as 290 years of history would.
    const std::size_t living = 10;
    const std::size_t dead = history_capacity - living;
    for (std::size_t i = 0; i < dead; ++i) {
        auto& d = w->archive[w->archive_count++];
        d.citizen = Citizen{}; d.citizen.id = w->next_citizen_id++;
        d.citizen.parent1 = 1; d.citizen.parent2 = 2; d.citizen.birth_tick = 1 + i;
        d.death_tick = 10 + i; d.cause = DeathCause::starvation;
    }
    for (std::size_t p = 0; p < living / 2; ++p) for (int k = 0; k < 2; ++k) {
        auto& c = w->descendants[w->descendant_count++];
        c = Citizen{}; c.id = w->next_citizen_id++; c.parent1 = 1; c.parent2 = 2;
        c.birth_tick = w->tick - 25 * ticks_per_year;
        c.x = static_cast<std::uint16_t>(10 + 10 * p); c.y = 10; c.health = 100; c.reproductive_drive = 100;
    }
    unsigned conceived = 0;
    for (unsigned o = 0; o < ticks_per_year / 600; ++o) {
        w->tick += 600;
        for (std::size_t i = 0; i < w->descendant_count; ++i) { w->descendants[i].hunger = 0; w->descendants[i].thirst = 0; }
        const auto before = w->pregnancy_count; attempt_conception(*w); conceived += unsigned(w->pregnancy_count - before);
    }
    std::printf("history_capacity=%zu descendant_capacity=%zu living=%zu archived=%zu\n",
                history_capacity, descendant_capacity, living, dead);
    PG_EXPECT(conceived > 0,
              "dead history does not limit births; >0 conceptions among 5 healthy co-located pairs",
              "%u conceptions in one year (lifecycle.hpp:43 blocks when living+dead+pregnant >= %zu)",
              conceived, history_capacity);
}
