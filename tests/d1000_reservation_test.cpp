#define PG_D1000_RESEARCH_PROBE
#include "../core/discovery_work.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
using namespace genesis::discovery;
static void check(bool ok,const char* why) {
    if(!ok) throw std::runtime_error(why);
}
int main() {
    try {
        auto w=std::unique_ptr<World>(new World);
        genesis::initialize(*w,42);
        State s{};
        auto& a=w->founders[0];
        auto& b=w->founders[1];
        a.health=100;a.hunger=0;a.thirst=0;a.action=Action::idle;
        b.health=1;
        auto& tile=local(*w,a);
        tile.wood=20;tile.stone=1;tile.food=0;
        w->tick=normal_cadence-1;
        s.known[0]=tech_bit(fire);
        auto& annual=s.annual[0][fire];
        annual.level=1;annual.historical_max=1;
        annual.checked=true;annual.last_year=0;
        annual.attempts=1;annual.advances=1;
        // Reservation must evaluate the upcoming tick, not the previous year.
        const ReserveWork reserve{s,probe_cadence};
        check(reserve(*w,a),"new year reserves known technology upgrade");
        --w->tick;
        check(!reserve(*w,a),"same year does not reserve duplicate work");
        ++w->tick;
        annual.level=5;annual.historical_max=5;
        check(!reserve(*w,a),"completed technology does not reserve work");
        annual.level=1;
        a.thirst=12;
        check(!reserve(*w,a),"urgent survival takes priority");
        a.thirst=0;
        tile.stone=0;
        check(!reserve(*w,a),"unaffordable work is not reserved");
        std::cout<<"PASS native d1000 work reservation\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 reservation: "<<e.what()<<'\n';
        return 1;
    }
}
