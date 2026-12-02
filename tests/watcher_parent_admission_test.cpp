#include "../core/ecology.hpp"
#include "../core/founder_policy.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    static World w{};
    initialize(w,42);
    Production p{};
    for(unsigned i=0;i<1200;++i) {
        assert(detail::step_world_observed(w,p,valid_population,
            [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
            NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},founder_policy::MortalParentAdmission{}));
        assert(w.pregnancy_count==0&&w.descendant_count==0);
    }
    assert(w.tick==1200);
    std::puts("PASS Watcher parent exclusion through authoritative tick");
}
