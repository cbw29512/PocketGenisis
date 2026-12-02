#include "../core/ecology.hpp"
#include "../core/garden_repopulation.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    static World w{};
    const founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    assert(garden::initialize_garden_world(w,42,s));
    w.tick=600;
    assert(garden::schedule_founder_gestation(w,s)==garden::ScheduleResult::scheduled);
    w.tick=w.pregnancies[0].due_tick;
    update_lifecycle(w,founder_policy::MortalParentAdmission{},true);
    assert(w.descendant_count==1);
    const auto born=w.descendants[0].birth_tick;
    auto step=[&]() {
        Production p{};
        assert(detail::step_world_observed(w,p,valid_population,
            [](TickPhase) noexcept {},NoDiscretionaryWork{},NoReserveFood{},
            NoRecoveryBonus{},NaturalFoodRenewal{},ExistingOldAge{},
            founder_policy::MortalParentAdmission{},true));
    };
    for(auto age:{0u,2u,12u,17u}) {
        w.tick=born+age*ticks_per_year;
        for(unsigned i=0;i<120;++i) {
            step();
            const auto& c=w.descendants[0];
            assert(w.descendant_count==1&&w.archive_count==0);
            assert(c.health==100&&c.hunger==0&&c.thirst==0&&!is_ill(c));
            assert(founder_policy::contains(s,c.x,c.y));
        }
    }
    w.tick=born+18*ticks_per_year-1;
    assert(founder_policy::protected_child(w.descendants[0],w.tick));
    step();
    assert(!founder_policy::protected_child(w.descendants[0],w.tick));
    step();
    assert(w.descendants[0].hunger>0&&w.descendants[0].thirst>0);
    assert(valid_population(w));
    std::puts("PASS Garden childhood and adulthood boundary");
}
