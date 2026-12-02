#include "../core/garden_repopulation.hpp"
#include "../core/lifecycle.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    using garden::ScheduleResult;
    static World w{};
    initialize(w,42);
    founder_policy::Sanctuary s{0,0,3,3,founder_policy::Phase::founding};
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::invalid);
    // Invalid creation must leave the existing world untouched.
    auto invalid=s;invalid.x=1;
    assert(!garden::initialize_garden_world(w,99,invalid));
    assert(w.seed==42&&w.founders[0].x==width/2);
    assert(garden::initialize_garden_world(w,42,s));
    assert(valid_population(w));
    for(const auto& founder:w.founders)
        assert(founder_policy::contains(s,founder.x,founder.y));
    s.phase=founder_policy::Phase::observing;
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::observing);
    s.phase=founder_policy::Phase::founding;
    w.tick=1;
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::off_cadence);
    w.tick=600;
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::scheduled);
    assert(valid_population(w));
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::busy);
    assert(w.pregnancy_count==1&&w.next_citizen_id==3);
    w.tick=w.pregnancies[0].due_tick;
    // Deliberately stress legacy Watcher fields: delivery must ignore them.
    for(auto& founder:w.founders) {
        founder.personality.fill(100);
        founder.health=1;
        for(auto& disease:founder.diseases) disease.resistance=0;
    }
    update_lifecycle(w,founder_policy::MortalParentAdmission{},true);
    assert(w.descendant_count==1&&w.archive_count==0);
    const auto& child=w.descendants[0];
    assert(child.health==100&&child.birth_outcome==BirthOutcome::normal);
    for(const auto& founder:w.founders) assert(founder.health==1);
    for(std::size_t i=0;i<child.personality.size();++i)
        assert(child.personality[i]==garden::birth_personality(w.seed,child.id,static_cast<unsigned>(i)));
    for(std::size_t i=0;i<child.diseases.size();++i)
        assert(child.diseases[i].resistance==garden::birth_personality(w.seed,child.id,100u+static_cast<unsigned>(i)));
    // Independently verify deterministic dice bounds across many identities.
    for(std::uint64_t id=3;id<1003;++id) {
        const auto score=garden::birth_attribute(42,id,capability::strength_domain);
        assert(score>=15&&score<=90&&score%5==0);
        assert(score==garden::birth_attribute(42,id,capability::strength_domain));
    }
    assert(w.pregnancy_count==0&&w.next_citizen_id==4);
    assert(w.descendant_count+w.archive_count==1);
    assert(w.seed==42&&w.tick==600+gestation_ticks);
    assert(valid_population(w));
    s.phase=founder_policy::Phase::repopulating;
    // The scheduler rejects off-cadence calls even during recovery.
    ++w.tick;
    assert(garden::schedule_founder_gestation(w,s)==ScheduleResult::off_cadence);
    std::puts("PASS Garden gestation guards and lifecycle identity");
}
