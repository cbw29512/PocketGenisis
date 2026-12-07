#include "../core/local_conflict.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace conflict=local_conflict;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=20*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w->descendants[i];c.id=i+3;c.birth_tick=1;
            c.parent1=1;c.parent2=2;c.x=10;c.y=10;c.health=80;c.hunger=25;
            c.personality.fill(50);
        }
        auto& a=w->descendants[0];auto& b=w->descendants[1];
        auto& stock=w->tiles[10*width+10];stock.food=1;
        const conflict::Contact contact{3,4,conflict::Resource::food,{true,true,true}};
        const conflict::Policy p{500,{30,30,30}};
        const auto assessed=conflict::assess(*w,contact,p);
        check(assessed.admitted&&assessed.stock==1&&assessed.actor_need==25&&
              assessed.other_need==25,"real local competing demand");
        for(auto n:assessed.distribution.count)check(n>0,"no forced personality outcome");
        auto bad=contact;bad.other=1;
        check(!conflict::assess(*w,bad,p).admitted,"founder refused");
        bad.other=3;check(!conflict::assess(*w,bad,p).admitted,"self refused");
        b.x=11;check(!conflict::assess(*w,contact,p).admitted,"co-location required");b.x=10;
        b.hunger=0;check(!conflict::assess(*w,contact,p).admitted,"real shared need required");b.hunger=25;
        b.thirst=30;check(!conflict::assess(*w,contact,p).admitted,"different first need");b.thirst=0;
        b.health=0;check(!conflict::assess(*w,contact,p).admitted,"dead target refused");b.health=80;
        b.birth_tick=w->tick-10*ticks_per_year;
        check(!conflict::assess(*w,contact,p).admitted,"child refused");b.birth_tick=1;
        stock.food=0;check(!conflict::assess(*w,contact,p).admitted,"empty tile no contested portion");
        stock.food=2;check(!conflict::assess(*w,contact,p).admitted,"enough portions");stock.food=1;
        founder_policy::Sanctuary eden{10,10,1,1};
        check(!conflict::assess(*w,contact,p,&eden).admitted,"sanctuary refused");
        check(!conflict::assess(*w,contact,{1000,{30,30,30}}).admitted,"no forced gate");
        a.personality[personality_policy::risk_tolerance]=0;
        auto low=conflict::assess(*w,contact,p);
        a.personality[personality_policy::risk_tolerance]=100;
        auto high=conflict::assess(*w,contact,p);
        check(low.inputs.factor[conflict::confront]==100&&high.inputs.factor[conflict::confront]==100&&
              low.distribution.count[conflict::retreat]>high.distribution.count[conflict::retreat],
              "risk affects retreat, not aggression affinity");
        bool admitted=false,missed=false;
        const auto streams=w->streams;
        for(unsigned seed=1;seed<1000;++seed){
            w->seed=seed;
            const auto r=conflict::evaluate(*w,contact,p);
            const auto again=conflict::detail::evaluate_assessed(w->seed,
                conflict::assess(*w,contact,p),p);
            check(r.gate_roll==again.gate_roll&&r.choice_roll==again.choice_roll&&
                  r.choice==again.choice,"deterministic private rolls");
            if(r.gate_roll<p.winning_faces){
                admitted=true;check(r.choice<conflict::count&&r.choice_roll<100,"real personal draw");
                auto only=contact;only.available={false,true,false};
                const auto single=conflict::evaluate(*w,only,p);
                check(single.choice==conflict::negotiate&&single.choice_roll==conflict::no_choice_roll,
                      "one available response consumes no personal die");
            }else{
                missed=true;check(r.choice==conflict::count&&r.choice_roll==conflict::no_choice_roll,
                                  "failed gate produces no choice");
            }
        }
        check(admitted&&missed,"both gate outcomes observed");
        for(std::size_t i=0;i<streams.size();++i)
            check(streams[i].state==w->streams[i].state,"shared streams unchanged");
        check(a.health==80&&b.health==80&&stock.food==1&&w->archive_count==0,
              "candidate cannot consume resources or injure Pixels");
        std::cout<<"PASS local conflict opportunity and deterministic response\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
