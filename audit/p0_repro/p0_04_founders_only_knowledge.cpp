// P0-4 (audit D4): only the two immortal founders can hold knowledge, run
// experiments or own construction. core/discovery.hpp:63 (known is
// std::array<Mask,2>), discovery.hpp:139-151 (candidates only from founders),
// construction.hpp:184-232 (owners are founders 0/1).
// Fixture: both founders incapacitated (health 10 -> not available), one
// curious, fed, healthy adult Pixel standing on a tile with ample wood/stone/food.
// Run one year of research opportunities at the probe cadence.
// Fixed engine: the mortal Pixel can start (and eventually complete) research.
#include "integrated_profile.hpp"
#include "discovery.hpp"
#include "construction.hpp"
#include "common.hpp"
#include <memory>
using namespace genesis;
int main() {
    auto w = std::make_unique<World>();
    initialize(*w, 31);
    w->tick = 40 * ticks_per_year;
    for (auto& t : w->tiles) { t.food = 500; t.wood = 500; t.stone = 500; t.water = 500; }
    for (auto& f : w->founders) { f.health = 10; f.hunger = 0; f.thirst = 0; } // injured, recovering
    auto& p = w->descendants[w->descendant_count++];
    p = Citizen{}; p.id = w->next_citizen_id++; p.parent1 = 1; p.parent2 = 2;
    p.birth_tick = w->tick - 30 * ticks_per_year; p.x = 50; p.y = 30; p.health = 100;
    p.personality = {100, 50, 50, 100, 50, 50}; p.purpose = Purpose::inventor;
    discovery::State k{};
    construction::State sites{};
    unsigned started = 0, by_mortal = 0, builds_by_mortal = 0;
    for (std::uint64_t i = 0; i < ticks_per_year; ++i) {
        ++w->tick;
        p.hunger = 0; p.thirst = 0; p.action = Action::idle;
        const auto e = discovery::advance(*w, k, discovery::probe_cadence);
        if (e.kind == discovery::EventKind::started) { ++started; if (e.founder > 2) ++by_mortal; }
        const auto c = construction::advance(*w, k, sites);
        if (c.kind == construction::EventKind::started && c.builder > 2) ++builds_by_mortal;
    }
    std::printf("sizeof(State::known)/sizeof(Mask) = %zu holders (expected: per-Pixel)\n",
                sizeof(k.known) / sizeof(k.known[0]));
    PG_EXPECT(by_mortal > 0,
              "an available adult Pixel can experiment while founders are incapacitated",
              "research starts=%u, by mortal Pixels=%u, construction starts by mortals=%u",
              started, by_mortal, builds_by_mortal);
}
