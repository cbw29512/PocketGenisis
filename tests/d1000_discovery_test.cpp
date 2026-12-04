#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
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
        tile.wood=40;tile.stone=8;tile.food=0;
        w->tick=19*normal_cadence;
        check(advance(*w,s,probe_cadence).kind==EventKind::none,"watcher admission");
        check(tile.wood==40&&s.attempts==0&&s.known[0]==0&&s.known[1]==0,"watcher labor");
        auto& m=w->descendants[0];
        m.id=3;m.health=100;m.birth_tick=1;m.parent1=1;m.parent2=2;
        m.x=a.x;m.y=a.y;m.action=Action::idle;m.personality[0]=m.personality[3]=50;
        w->descendant_count=1;
        for(unsigned level=1;level<=5;++level) {
            w->tick=(18+level)*normal_cadence;
            tile.stone=1;
            const auto before=tile.wood;
            const auto started=advance(*w,s,probe_cadence);
            check(started.kind==EventKind::started&&started.founder==3,"paid mortal admission");
            check(s.job.tech==fire&&s.job.researcher==3&&tile.wood==before-2&&tile.stone==0,"fire material debit");
            const auto admission_rng=w->streams[research].state;
            for(unsigned i=0;i<work_required;++i)
                check(advance(*w,s,probe_cadence).kind==EventKind::none,"same tick no completion");
            check(s.job.work==0&&s.job.active&&w->streams[research].state==admission_rng,
                  "same tick no work or random draw");
            bool found=false;
            for(std::uint64_t seed=0;seed<10000;++seed) {
                Rng rng{seed};std::uint32_t roll{};
                rng.bounded(probability::faces,roll);
                if(roll==0) {w->streams[research].state=seed;found=true;break;}
            }
            check(found,"winning fixture");
            for(unsigned i=0;i<work_required;++i) {++w->tick;advance(*w,s,probe_cadence);}
            check(s.community_count==1&&s.communities[0].annual[fire].level==level,"annual advancement");
            tile.stone=1;w->tick+=probe_cadence;
            const auto stock=tile.wood;
            const auto rng=w->streams[research].state;
            check(advance(*w,s,probe_cadence).kind==EventKind::none,"duplicate or complete");
            check(tile.wood==stock&&tile.stone==1&&w->streams[research].state==rng,"no duplicate expenditure");
        }
        check(s.attempts==5&&s.successes==5&&s.material_wood==10&&s.material_stone==5,"accounting");
        auto& learner=w->descendants[1];
        learner.id=4;learner.health=100;learner.birth_tick=1;learner.parent1=1;learner.parent2=2;
        // Adjacent to the Founder, but not co-located with the existing
        // researcher: the learner must open a separate community to exercise
        // Founder-archive teaching rather than inherit community knowledge.
        learner.x=static_cast<std::uint16_t>(a.x+1);learner.y=a.y;
        learner.action=Action::idle;
        w->descendant_count=2;
        // The preceding single-mortal scan started the 60-tick teaching cooldown.
        w->tick+=probe_cadence;
        const auto taught=teach(*w,s);
        check(taught.kind==EventKind::taught&&taught.founder==4,"local mortal teaching");
        check(s.teachings==1&&s.attempts==5&&(s.holders[holder_index(s,4)].known&tech_bit(fire)),
              "teaching is not research");
        check(s.known[0]==0&&s.known[1]==0,"teaching did not enter a watcher");
        std::cout<<"PASS native d1000 discovery integration\n";
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"FAIL native d1000 discovery: "<<e.what()<<'\n';
        return 1;
    }
}
