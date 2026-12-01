// P0-5a (audit D5): lifespan is pre-rolled at birth (60..80) and enforced as
// a validated invariant; default old-age death is deterministic.
// core/lifecycle.hpp:137-139 (lifespan_years = 60 + U[0,20]),
// core/mortality.hpp:44 (death when age >= lifespan_years),
// core/population.hpp:159 (validator rejects lifespan outside 60..80).
// Fixed engine: mortality is an age/condition hazard; no stored death age;
// survival past 80 is possible (rare); a citizen's death is not decided at birth.
#include "integrated_profile.hpp"
#include "lifecycle.hpp"
#include "mortality.hpp"
#include "common.hpp"
#include <memory>
using namespace genesis;
int main() {
    auto w = std::make_unique<World>();
    initialize(*w, 51);
    w->tick = 200 * ticks_per_year;
    // Two otherwise identical healthy Pixels aged exactly 70 on their birthday.
    Citizen a{}; a.id = 3; a.parent1 = 1; a.parent2 = 2; a.birth_tick = w->tick - 70 * ticks_per_year; a.health = 100;
    Citizen b = a; b.id = 4;
    a.lifespan_years = 70;  // pre-rolled at birth
    b.lifespan_years = 71;
    const ExistingOldAge rule{};
    const bool a_dies = rule(*w, a), b_dies = rule(*w, b);
    // Re-evaluate 1,000 times: a deterministic rule always gives the same answer.
    unsigned a_deaths = 0; for (int i = 0; i < 1000; ++i) a_deaths += rule(*w, a);
    // Validator: a Pixel who reaches 81+ cannot exist in a valid world.
    w->descendants[0] = a; w->descendants[0].lifespan_years = 95; w->descendant_count = 1;
    w->next_citizen_id = 4; w->descendants[0].birth_tick = w->tick - 20 * ticks_per_year;
    const bool long_life_valid = valid_population(*w);
    // Birth roll range: sample many deliveries' range directly from the rule text.
    std::printf("age 70, lifespan_years=70 -> dies=%d ; lifespan_years=71 -> dies=%d ; repeat deaths=%u/1000\n",
                a_dies, b_dies, a_deaths);
    std::printf("valid_population accepts lifespan_years=95: %d\n", long_life_valid);
    PG_EXPECT(!(a_dies && !b_dies) && long_life_valid,
              "death is not determined by a birth-time lifespan field; ages above 80 are representable",
              "identical Pixels differ only by pre-rolled lifespan -> %s; lifespan 95 valid=%d",
              (a_dies && !b_dies) ? "one dies deterministically" : "same hazard", long_life_valid);
}
