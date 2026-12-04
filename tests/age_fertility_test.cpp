#define PG_DISPOSABLE_SCALE_PROBE
#define PG_AGE_FERTILITY_LAB_PROBE
#include "ecology.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace af=age_fertility;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

static bool attempt(World& w,std::uint64_t seed,unsigned age){
    w.seed=seed;w.streams[reproduction]=Rng{seed};
    w.pregnancy_count=0;w.pregnancies[0]={};
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];c=Citizen{};
        c.id=3+i;c.parent1=1;c.parent2=2;
        c.birth_tick=w.tick-(i?25:age)*ticks_per_year;
        c.x=width/2;c.y=height/2;
        c.purpose=Purpose::gatherer;
#ifdef PG_REPRODUCTIVE_DRIVE_PROBE
        c.reproductive_drive=50;
#endif
    }
    attempt_conception(w);
    if(w.pregnancy_count){
        const auto& p=w.pregnancies[0];
        check(w.pregnancy_count==1&&p.parent1==3&&p.parent2==4&&
            p.due_tick==w.tick+gestation_ticks,"existing gestation transaction");
    }
    return w.pregnancy_count!=0;
}
int main(){
    try{
        for(const auto a:af::curve)check(af::relative(a.age)==a.bps,"curve anchor");
        check(af::relative(17)==0&&af::relative(18)==8000&&
            af::relative(54)==20&&af::relative(55)==0&&af::relative(150)==0,
            "fertility age limits");
        for(unsigned age=26;age<=150;++age)
            check(af::relative(age)<=af::relative(age-1),"decline after peak");
        check(af::for_parent(1,0,150*ticks_per_year,ticks_per_year)==af::scale&&
            af::for_parent(2,0,1000*ticks_per_year,ticks_per_year)==af::scale,
            "founders remain fertile");
        check(af::pair(10000,100)==100,"limiting parent");
        check(!af::passes(43,600,3,4,0)&&af::passes(43,600,3,4,af::scale),
            "zero and peak endpoints");
        auto w=std::make_unique<World>();initialize(*w,43);
        w->tick=60*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
        for(auto& f:w->founders)f.health=1;
        auto& tile=w->tiles[(height/2)*width+width/2];tile.food=tile.water=100;
        unsigned young=0,older=0;
        for(std::uint64_t seed=1;seed<=8192;++seed){
            const bool peak=attempt(*w,seed,25);
            const auto state=w->streams[reproduction].state;
            const bool late=attempt(*w,seed,50);
            check(!late||peak,"age only suppresses an eligible conception");
            check(state==w->streams[reproduction].state,"no extra shared RNG draw");
            check(af::passes(seed,w->tick,3,4,100)==af::passes(seed,w->tick,4,3,100),
                "order-independent pair roll");
            young+=peak;older+=late;
        }
        check(young>500&&older>0&&older*30<young,"lower but nonzero late fertility");
        check(!attempt(*w,43,55),"elder cannot conceive");
        std::cout<<"PASS age fertility: peak="<<young<<" age50="<<older<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
