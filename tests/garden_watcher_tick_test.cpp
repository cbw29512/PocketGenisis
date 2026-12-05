#include "../core/ecology.hpp"
#include "../core/garden_repopulation.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    static World w{};
    founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    assert(garden::initialize_garden_world(w,42,s));
    for(auto& founder:w.founders){founder.hunger=100;founder.thirst=100;}
    for(unsigned i=0;i<3600;++i) {
        Production p{};
        assert(detail::step_world_observed(w,p,valid_population,
            [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
            NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},
            founder_policy::MortalParentAdmission{},true,&s));
        for(const auto& f:w.founders) {
            assert(f.health==100&&f.hunger==0&&f.thirst==0);
            assert(!is_ill(f));
            assert(founder_policy::contains(s,f.x,f.y));
        }
    }
    assert(w.tick==3600&&w.archive_count==0&&w.pregnancy_count==0);
    assert(valid_population(w));
    std::puts("PASS protected Watcher ecology ticks");
}
