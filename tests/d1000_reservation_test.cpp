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
        b.health=100;b.hunger=0;b.thirst=0;b.action=Action::idle;
        auto& worker=w->descendants[0];
        worker.id=3;worker.health=100;worker.birth_tick=1;worker.parent1=1;worker.parent2=2;
        worker.x=a.x;worker.y=a.y;worker.action=Action::idle;
        auto& other=w->descendants[1];
        other=worker;other.id=4;
        auto& child=w->descendants[2];
        child=worker;child.id=5;child.birth_tick=w->tick;
        w->descendant_count=3;
        w->tick=19*normal_cadence;
        child.birth_tick=w->tick-10*normal_cadence;
        s.job.active=true;s.job.researcher=3;s.job.tech=fire;s.job.last_work_tick=w->tick;
        const ReserveWork reserve{s,probe_cadence};
        check(reserve(*w,worker),"the active researcher is reserved");
        check(!reserve(*w,other),"another adult keeps an occupation");
        check(!reserve(*w,child),"a child is not reserved");
        check(!reserve(*w,a)&&!reserve(*w,b),"a watcher is not reserved");
        worker.action=Action::move;
        check(!reserve(*w,worker),"a busy action is not also research");
        worker.action=Action::idle;
        s.job.active=false;s.job.researcher=0;
        check(!reserve(*w,worker),"eligibility alone does not take the labor slot");
        std::cout<<"PASS native d1000 work reservation\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 reservation: "<<e.what()<<'\n';
        return 1;
    }
}
