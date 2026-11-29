#define PG_INHERITED_INTELLIGENCE_PROBE
#include "../core/discovery.hpp"
#include "../core/lifecycle.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        check(a.intelligence==capability::founding_score(42,1,capability::intelligence_domain),"founding score");
        for(unsigned k=0;k<discovery::tech_count;++k){
            const auto tech=static_cast<discovery::Tech>(k);
            for(auto trait:{0u,50u,100u}){
                a.personality[0]=a.personality[3]=static_cast<std::uint8_t>(trait);
                a.intelligence=0;const auto low=discovery::chance(a,tech);
                a.intelligence=50;const auto mid=discovery::chance(a,tech);
                a.intelligence=100;const auto high=discovery::chance(a,tech);
                const auto reference=int(discovery::rules[k].chance)+(2*int(trait)-100)/20;
                check(low>0&&low<mid&&mid<high&&high<100,"bounded genuine advantage");
                check(mid==unsigned(reference),"neutral exact parity");
            }
        }
        a.personality[0]=a.personality[3]=50;
        b.health=10;
        auto trial=[&](unsigned score,unsigned roll){
            discovery::State s{};
            a.intelligence=static_cast<std::uint8_t>(score);
            auto& tile=discovery::local(*w,a);
            tile.wood=2;tile.stone=1;tile.food=0;
            w->tick=100;a.action=Action::idle;a.hunger=a.thirst=0;
            const auto start=discovery::advance(*w,s,1);
            check(start.kind==discovery::EventKind::started&&start.tech==discovery::fire&&tile.wood==0&&tile.stone==0,"actual paid experiment");
            std::uint64_t seed=0;
            for(;;++seed){Rng rng{seed};std::uint32_t value{};rng.bounded(100,value);if(value==roll)break;}
            w->streams[research].state=seed;
            discovery::Event end{};
            for(unsigned i=0;i<discovery::work_required;++i){
                ++w->tick;end=discovery::advance(*w,s,1);
            }
            check(s.attempts==1&&s.successes+s.failures==1,"one completed experiment");
            return end.kind;
        };
        check(trial(0,0)==discovery::EventKind::discovered,"low score can succeed");
        check(trial(100,99)==discovery::EventKind::failed,"high score can fail");
        check(trial(0,65)==discovery::EventKind::failed&&trial(100,65)==discovery::EventKind::discovered,"matched roll advantage");
        a.intelligence=80;b.intelligence=60;
        deliver(*w,a,b);
        const auto& born=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(born.intelligence==capability::inherited_score(42,3,80,60,capability::intelligence_domain),"real birth inheritance");
        a.intelligence=101;check(!valid_agent(a),"invalid score");
        std::cout<<"PASS intelligence odds, real paid experiments, low success and high failure\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
