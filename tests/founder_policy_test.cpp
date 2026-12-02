#include "../core/founder_policy.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    using namespace genesis::founder_policy;
    Citizen c{};
    const auto now=20*ticks_per_year;
    assert(!may_work(c,now));
    c.id=1;assert(!may_work(c,now));
    c.id=2;assert(!may_work(c,now));
    c.id=3;assert(may_work(c,now));
    c.birth_tick=3*ticks_per_year;assert(!may_work(c,now));
    c.birth_tick=now+1;assert(!may_work(c,now));
    c.birth_tick=0;c.health=0;assert(!may_work(c,now));
    c.health=100;assert(may_work(c,60*ticks_per_year));
    Sanctuary s{10,20,2,3,Phase::founding};
    assert(valid(s)&&contains(s,10,20)&&contains(s,11,22));
    assert(!contains(s,12,22)&&!contains(s,10,23));
    assert(!contains(s,9,20));
    s.x=width-1;assert(!valid(s));
    s={};assert(!valid(s));
    std::puts("PASS Watcher identity and sanctuary policy");
}
