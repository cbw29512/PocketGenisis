#include "../core/garden_observer.hpp"
#include <cassert>
#include <cstdio>

int main() {
    using namespace genesis;
    static World w{};
    const auto s=garden::upper_left(3,3);
    w.founders[0].id=1;w.founders[1].id=2;
    w.founders[1].x=2;
    w.descendant_count=3;
    w.descendants[0].id=3;w.descendants[0].x=2;
    w.descendants[1].id=4;w.descendants[1].x=3;
    w.descendants[2].id=5;w.descendants[2].health=0;
    const auto archive=discovery::tech_bit(discovery::fire);
    const auto v=garden::inspect(w,s,2,2,archive);
    assert(v.available&&v.founders==2&&v.mortals==1&&v.total()==3);
    assert(v.archived==archive);
    assert(!garden::inspect(w,s,3,0,archive).available);
    assert(!garden::inspect(w,garden::upper_left(0,3),0,0,archive).available);
    w.descendant_count=w.descendants.size()+1;
    assert(!garden::inspect(w,s,0,0,archive).available);
    std::puts("PASS Garden occupancy and archive projection");
}
