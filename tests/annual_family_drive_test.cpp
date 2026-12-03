#define PG_DISPOSABLE_SCALE_PROBE
#define PG_AGE_FERTILITY_LAB_PROBE
#define PG_FATIGUE_PROBE
#define PG_REPRODUCTIVE_DRIVE_PROBE
#define PG_ANNUAL_FAMILY_PROBE
#include "../core/lifecycle.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace a=annual_family;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void fixture(World& w,std::uint64_t seed,unsigned drive){
    initialize(w,seed);
    constexpr auto year=31u;
    w.tick=(year-1)*ticks_per_year+a::slot(seed,3,year)*600;
    w.descendant_count=2;w.next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];c=Citizen{};c.id=i+3;
        c.parent1=1;c.parent2=2;c.birth_tick=w.tick-25*ticks_per_year;
        c.x=10;c.y=10;c.purpose=Purpose::gatherer;
        c.reproductive_drive=static_cast<std::uint8_t>(drive);
    }
    w.tiles[10*width+10].food=w.tiles[10*width+10].water=100;
}
int main(){
    try{
        auto world=std::make_unique<World>();auto& w=*world;
        fixture(w,42,50);
        check(a::chance(w.descendants[0],w.descendants[1],w.tick)==250,
              "midpoint drive threshold");
        fixture(w,42,100);
        check(a::chance(w.descendants[0],w.descendants[1],w.tick)==450,
              "high drive threshold");
        fixture(w,42,0);
        check(a::chance(w.descendants[0],w.descendants[1],w.tick)==50,
              "low drive threshold");
        unsigned low=0,high=0;
        for(unsigned seed=0;seed<512;++seed){
            fixture(w,seed,0);
            const auto stream=w.streams[reproduction].state;
            attempt_conception(w);low+=w.pregnancy_count;
            check(w.streams[reproduction].state==stream,"mortal draw is independent");
            fixture(w,seed,90);
            attempt_conception(w);high+=w.pregnancy_count;
            if(w.pregnancy_count){
                check(w.pregnancy_count==1&&valid_gestations(w),"one real gestation");
                check(w.descendants[0].reproductive_drive<=60&&w.descendants[1].reproductive_drive<=60,
                      "motivation decreases after conception");
            }
            fixture(w,seed,100);
            w.tiles[10*width+10].food=0;
            attempt_conception(w);check(!w.pregnancy_count,"scarcity still prevents conception");
            fixture(w,seed,100);
            w.descendants[0].fatigue=90;
            attempt_conception(w);check(!w.pregnancy_count,"fatigue still prevents conception");
        }
        check(low>0&&high>low&&high<512,"local motivation changes actual annual outcomes");
        std::cout<<"PASS annual drive integration low="<<low<<" high="<<high<<'\n';return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
