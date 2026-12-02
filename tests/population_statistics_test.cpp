#include "../core/garden_tick.hpp"
#include "../core/population_statistics.hpp"
#include <cassert>
int main() {
    using namespace genesis;
    static World w{};
    founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    assert(garden::initialize_garden_world(w,42,s));
    PopulationStatistics stats{};
    assert(population_statistics(w,stats));
    assert(stats.issued==0&&stats.living==0&&stats.deaths==0);
    for(std::uint64_t i=0;i<ticks_per_year;++i) {
        Production p{};
        assert(garden::step(w,s,p,20));
    }
    assert(population_statistics(w,stats));
    assert(stats.living>0&&stats.issued==stats.living+stats.deaths);
    assert(stats.stages[0]==stats.living);
    assert(stats.oldest_living_ticks>0);
    assert(stats.deaths==0&&stats.longest_completed_ticks==0);
    const auto issued=stats.issued;
    ++w.next_citizen_id;
    assert(!population_statistics(w,stats));
    assert(stats.issued==issued);
}
