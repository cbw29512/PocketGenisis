#include "../core/garden_tick.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    static World w{};
    founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    assert(garden::initialize_garden_world(w,42,s));
    Production p{};
    for(std::uint64_t i=0;i<600+gestation_ticks;++i)
        assert(garden::step(w,s,p,1));
    assert(w.descendant_count==1&&s.phase==founder_policy::Phase::observing);
    const auto id=w.descendants[0].id;
    w.tick=w.descendants[0].birth_tick+18*ticks_per_year-1;
    assert(garden::step(w,s,p,1));
    assert(w.descendants[0].id==id);
    // The legacy multi-tile fixture may need multiple legal steps.
    for(unsigned n=0;n<s.columns&&founder_policy::contains(s,w.descendants[0].x,w.descendants[0].y);++n) {
        const auto x=w.descendants[0].x;
        assert(garden::enforce_boundary(w,s));
        assert(w.descendants[0].x==x+1);
    }
    assert(!founder_policy::contains(s,w.descendants[0].x,w.descendants[0].y));
    assert(valid_population(w));
    std::puts("PASS Garden founding and adulthood departure");
}
