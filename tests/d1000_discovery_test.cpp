#define PG_D1000_RESEARCH_PROBE
#include "../core/discovery.hpp"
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
        // Founder odds must be invariant under stored legacy personality values.
        const auto original=a.personality;
        a.personality.fill(0);
        check(chance(a,fire)==rules[fire].chance,"statless founder minimum");
        a.personality.fill(100);
        check(chance(a,fire)==rules[fire].chance,"statless founder maximum");
        a.personality=original;
        b.health=1;
        a.health=100;a.hunger=0;a.thirst=0;a.action=Action::idle;
        auto& tile=local(*w,a);
        tile.wood=20;tile.stone=1;tile.food=0;
        for(unsigned level=1;level<=5;++level) {
            w->tick=level*normal_cadence;
            tile.stone=1;
            const auto before=tile.wood;
            check(advance(*w,s,probe_cadence).kind==EventKind::started,"paid admission");
            check(s.job.tech==fire&&tile.wood==before-2&&tile.stone==0,"fire material debit");
            // Repeated calls cannot manufacture paid work or consume RNG.
            const auto admission_rng=w->streams[research].state;
            for(unsigned i=0;i<work_required;++i)
                check(advance(*w,s,probe_cadence).kind==EventKind::none,"same tick no completion");
            check(s.job.work==0&&s.job.active&&w->streams[research].state==admission_rng,
                  "same tick no work or random draw");
            // Find a reproducible winning native d1000 draw.
            bool found=false;
            for(std::uint64_t seed=0;seed<10000;++seed) {
                Rng rng{seed};std::uint32_t roll{};
                rng.bounded(probability::faces,roll);
                if(roll==0) {w->streams[research].state=seed;found=true;break;}
            }
            check(found,"winning fixture");
            for(unsigned i=0;i<work_required;++i) {++w->tick;advance(*w,s,probe_cadence);}
            check(s.annual[0][fire].level==level,"annual advancement");
            tile.stone=1;w->tick+=probe_cadence;
            const auto stock=tile.wood;
            const auto rng=w->streams[research].state;
            check(advance(*w,s,probe_cadence).kind==EventKind::none,"duplicate or complete");
            check(tile.wood==stock&&tile.stone==1&&w->streams[research].state==rng,"no duplicate expenditure");
        }
        check(s.attempts==5&&s.successes==5,"accounting");
        b.health=100;b.hunger=0;b.thirst=0;b.action=Action::idle;
        b.x=a.x;b.y=a.y;
        check(teach(*w,s).kind==EventKind::taught,"local teaching");
        check(s.annual[1][fire].level==1&&s.annual[1][fire].attempts==0,"teaching is not research");
        std::cout<<"PASS native d1000 discovery integration\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 discovery: "<<e.what()<<'\n';
        return 1;
    }
}
