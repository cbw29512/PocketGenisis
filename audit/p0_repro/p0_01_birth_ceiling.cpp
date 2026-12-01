// P0-1 (audit D1): world-wide single-pair conception lottery.
// core/lifecycle.hpp:35-97 evaluates ONE pair per 600-tick opportunity for the
// whole planet, so conceptions/year do not scale with the number of eligible
// couples. Fixture: N healthy, fed, motivated adult pairs, each pair alone on
// its own tile with ample food/water, run one biological year of opportunities.
// Fixed engine: conceptions grow ~linearly with eligible pairs (each pair has
// its own hazard). Build: disposable 4096 profile (needed for >254 citizens).
#define PG_DISPOSABLE_SCALE_PROBE
#define PG_DISPOSABLE_4096_PROBE
#include "integrated_profile.hpp"
#include "lifecycle.hpp"
#include "common.hpp"
#include <memory>
using namespace genesis;
static unsigned conceptions_per_year(unsigned pairs, std::uint64_t seed) {
    auto w = std::make_unique<World>();
    initialize(*w, seed);
    w->tick = 30 * ticks_per_year;                     // descendants are 25 y old
    for (auto& t : w->tiles) { t.food = 200; t.water = 200; }
    for (auto& f : w->founders) { f.x = 0; f.y = 0; } // founders out of the way
    w->founders[1].x = 99; w->founders[1].y = 59;     // and apart from each other
    unsigned placed = 0;
    for (unsigned p = 0; p < pairs; ++p) {
        const unsigned tile = 101 + p * 2;            // distinct tiles, row-major
        for (int k = 0; k < 2; ++k) {
            auto& c = w->descendants[w->descendant_count++];
            c = Citizen{};
            c.id = w->next_citizen_id++;
            c.parent1 = 1; c.parent2 = 2;
            c.birth_tick = 5 * ticks_per_year;
            c.x = static_cast<std::uint16_t>(tile % width);
            c.y = static_cast<std::uint16_t>(tile / width);
            c.health = 100; c.reproductive_drive = 100;
            ++placed;
        }
    }
    unsigned conceived = 0;
    const auto end = w->tick + ticks_per_year;
    while (w->tick < end) {
        w->tick += 600;                                // every conception opportunity
        for (std::size_t i = 0; i < w->descendant_count; ++i) {
            auto& c = w->descendants[i]; c.hunger = 0; c.thirst = 0;
        }
        const auto before = w->pregnancy_count;
        attempt_conception(*w);
        conceived += unsigned(w->pregnancy_count - before);
    }
    (void)placed;
    return conceived;
}
int main() {
    const unsigned small = conceptions_per_year(50, 11);
    const unsigned large = conceptions_per_year(1000, 11);
    std::printf("eligible pairs=50   conceptions/yr=%u\n", small);
    std::printf("eligible pairs=1000 conceptions/yr=%u\n", large);
    std::printf("structural ceiling = 72 opportunities/yr x <=45%% = ~32/yr world-wide\n");
    PG_SETUP(small > 0, "fixture produced no conceptions at all");
    PG_EXPECT(large >= 5 * small,
              "conceptions scale with eligible pairs (1000 pairs >= 5x the 50-pair count)",
              "50 pairs -> %u, 1000 pairs -> %u (ratio %.2f)", small, large, double(large) / small);
}
