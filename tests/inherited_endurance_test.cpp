#define PG_FATIGUE_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#include "../core/lifecycle.hpp"
#include "../core/fatigue.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        for(auto id:{1u,2u,3u,999u}){
            unsigned low=0,mid=0,high=0;
            for(std::uint64_t tick=0;tick<1600;++tick){
                low+=capability::fatigue_increment(0,tick,id);
                const bool neutral=capability::fatigue_increment(50,tick,id);
                mid+=neutral;
                high+=capability::fatigue_increment(100,tick,id);
                check(neutral==((tick+id)%8==0),"neutral exact legacy parity");
            }
            check(low==250&&mid==200&&high==150,"bounded rate and monotonicity");
        }
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        check(a.endurance==capability::founding_endurance(42,1),"deterministic founder");
        for(unsigned id=3;id<1000;++id){
            const auto value=capability::inherited_endurance(42,id,60,40);
            check(value>=40&&value<=60,"bounded inherited variation");
            check(value==capability::inherited_endurance(42,id,40,60),"parent order invariant");
            check(capability::inherited_endurance(42,id,0,0)<=10,"low bound");
            check(capability::inherited_endurance(42,id,100,100)>=90,"high bound");
        }
        a.endurance=60;b.endurance=40;w->tick=100;
        deliver(*w,a,b);
        const auto& child=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(child.endurance==capability::inherited_endurance(42,3,60,40),"authoritative birth or fatal birth");
        Citizen low{},high{};low.id=high.id=3;low.endurance=0;high.endurance=100;
        for(std::uint64_t tick=0;tick<600;++tick){fatigue::accrue(low,tick);fatigue::accrue(high,tick);}
        check(low.rest_intent&&!high.rest_intent,"low endurance reaches rest first");
        check(fatigue::rest(low)&&low.action==Action::rest,"real rest action");
        auto invalid=low;invalid.endurance=101;
        check(!valid_agent(invalid),"invalid score rejected");
        check(low.hunger==0&&high.hunger==0&&low.health==100&&high.health==100,"no nutrition or health shortcut");
        std::cout<<"PASS inheritance, fatigue rates, rest, neutral parity and validation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
