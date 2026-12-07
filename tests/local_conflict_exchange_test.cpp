#include "../tools/lab_full_profile.hpp"
#include "../core/local_conflict_exchange.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=local_conflict;
namespace e=c::exchange;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static unsigned outcome(const e::Side& s){
    return !s.after?2u:s.damage?1u:0u;
}
int main(){
    try{
        auto w=std::make_unique<World>();
        w->tick=20*ticks_per_year;w->descendant_count=2;
        for(unsigned i=0;i<2;++i){
            auto& p=w->descendants[i];p.id=3+i;p.birth_tick=1;
            p.x=10;p.y=10;p.health=50;p.thirst=25;p.personality.fill(50);
        }
        w->tiles[10*width+10].water=1;
        const c::Pair pair{3,4,c::Resource::water,10,10,2};
        const c::Pair reverse{4,3,c::Resource::water,10,10,2};
        const e::Rules laws{500,300,100};
        std::array<bool,9> outcomes{};
        for(unsigned seed=1;seed<=10000;++seed){
            w->seed=seed;e::Result r{},swapped{};
            check(e::resolve(*w,pair,laws,nullptr,r)&&
                  e::resolve(*w,reverse,laws,nullptr,swapped),"valid two-party exchange");
            for(unsigned i=0;i<2;++i){
                const auto& a=r.sides[i];const auto& b=swapped.sides[i];
                check(a.id==b.id&&a.hit_roll==b.hit_roll&&a.damage_roll==b.damage_roll&&
                      a.after==b.after&&a.winning_faces==500,"symmetric deterministic result");
                check(a.health-a.after==a.damage&&a.after<=a.health,"common injury accounting");
                check((a.hit_roll>=a.winning_faces)==(a.damage_roll==c::no_gate),"unused draw sentinel");
            }
            outcomes[3*outcome(r.sides[0])+outcome(r.sides[1])]=true;
        }
        for(bool present:outcomes)check(present,"all nine physical outcome combinations possible");
        auto& strong=w->descendants[0];auto& weak=w->descendants[1];
        strong.strength=strong.endurance=strong.constitution=100;
        weak.strength=weak.endurance=weak.constitution=0;
        e::Result weighted{};
        check(e::resolve(*w,pair,laws,nullptr,weighted)&&
              weighted.sides[0].winning_faces<500&&weighted.sides[1].winning_faces>500&&
              weighted.sides[0].winning_faces+weighted.sides[1].winning_faces==1000,
              "actual capability comparison shifts both sides without forced outcome");
        check(strong.health==50&&weak.health==50&&w->archive_count==0&&
              w->tiles[10*width+10].water==1,"pure result does not mutate world");
        check(!e::resolve(*w,pair,{500,500,100},nullptr,weighted),"invalid certainty policy refused");
        const founder_policy::Sanctuary eden{10,10,1,1};
        check(!e::resolve(*w,pair,laws,&eden,weighted),"sanctuary excludes exchange");
        w->tiles[10*width+10].water=2;
        check(!e::resolve(*w,pair,laws,nullptr,weighted),"abundant stock excludes contention");
        std::cout<<"PASS symmetric conflict outcomes, capabilities, replay and scarcity\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
