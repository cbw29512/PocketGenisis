#define PG_ANNUAL_SENESCENCE_PROBE
#include "mortality.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;

static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
int main(){
    try{
        check(senescence::risk(39)==0&&senescence::risk(40)==2&&
              senescence::risk(80)==70&&senescence::risk(85)==135&&
              senescence::risk(100)==400&&senescence::risk(120)==999&&
              senescence::risk(140)==999,"risk anchors, interpolation and tail");
        for(unsigned age=1;age<=150;++age)
            check(senescence::risk(age)>=senescence::risk(age-1),"monotonic risk");
        using senescence::threshold_risk;
        check(threshold_risk(18)==0&&threshold_risk(44)==0&&
              threshold_risk(45)==2&&threshold_risk(95)==500&&
              threshold_risk(110)==999,"primitive candidate anchors");
        check(threshold_risk(49,5)==0&&threshold_risk(50,5)==2&&
              threshold_risk(54,10)==0&&threshold_risk(55,10)==2&&
              threshold_risk(105,10)==500,"technology shifts entire curve");
        check(threshold_risk(95,10,10)==500&&threshold_risk(44,0,100)==0,
              "loss reverses gains without young old-age deaths");
        for(unsigned age=1;age<=150;++age){
            check(threshold_risk(age)>=threshold_risk(age-1),"threshold monotonicity");
            check(threshold_risk(age,10)<=threshold_risk(age,5)&&
                  threshold_risk(age,5)<=threshold_risk(age),"benefit cannot raise risk");
        }
        auto w=std::make_unique<World>();initialize(*w,43);
        Citizen c{};c.id=3;c.birth_tick=1;c.lifespan_years=60;
        for(std::uint64_t id=3;id<10003;++id){
            c.id=id;
            const auto before=c.birth_tick+44*ticks_per_year;
            check(!senescence::threshold_due(w->seed,c,before),"no young death roll");
            const auto at=c.birth_tick+95*ticks_per_year;
            const bool base=senescence::threshold_due(w->seed,c,at);
            check(!senescence::threshold_due(w->seed,c,at,10)||base,"same birthday benefit");
            check(senescence::threshold_due(w->seed,c,at,10,10)==base&&
                  !senescence::threshold_due(w->seed,c,at+1),"cancellation and no reroll");
        }
        check(!senescence::threshold_due(w->seed,w->founders[0],120*ticks_per_year),
              "threshold founder exemption");
        // Select actual deterministic samples, not forced outcomes.
        std::uint64_t survivor=0,dead=0;
        for(std::uint64_t id=3;id<1000000&&(!survivor||!dead);++id){
            c.id=id;
            if(senescence::roll(w->seed,id,120)==999&&
               senescence::roll(w->seed,id,121)<999)survivor=id;
            if(senescence::roll(w->seed,id,120)<999)dead=id;
        }
        check(survivor&&dead,"rare pass and ordinary failure exist");
        c.id=survivor;
        const auto birthday=c.birth_tick+120*ticks_per_year;
        check(!senescence::due(w->seed,c,birthday)&&
              !senescence::due(w->seed,c,birthday+1),"pass 120; no daily reroll");
        check(senescence::due(w->seed,c,birthday+ticks_per_year),"next birthday independent");
        Citizen other=c;other.id=dead;
        check(senescence::due(w->seed,other,birthday)&&
              !senescence::due(w->seed,other,birthday-1)&&
              !senescence::due(w->seed,other,birthday+1),"failure only on birthday");
        check(!senescence::due(w->seed,w->founders[0],birthday)&&
              !senescence::due(w->seed,w->founders[1],birthday),"immortal founders");
        w->descendant_count=2;w->descendants[0]=c;w->descendants[1]=other;
        w->tick=birthday;
        const auto streams=w->streams;
        update_mortality(*w);
        check(w->descendant_count==1&&w->descendants[0].id==survivor&&
              w->archive_count==1&&w->archive[0].citizen.id==dead&&
              w->archive[0].cause==DeathCause::old_age,"real mortality and archive");
        for(unsigned i=0;i<stream_count;++i)
            check(w->streams[i].state==streams[i].state,"no shared RNG mutation");
        w->tick=birthday+ticks_per_year;
        update_mortality(*w);
        check(!w->descendant_count&&w->archive_count==2&&
              w->archive[1].citizen.id==survivor,"survivor can die later");
        // Independently sample a complete age-only cohort, not a world
        // population with births, disease, starvation or censoring.
        unsigned reach80=0,reach90=0,reach100=0;
        for(std::uint64_t id=3;id<100003;++id){
            for(unsigned age=40;age<=100;++age){
                if(age==80)++reach80;
                if(age==90)++reach90;
                if(age==100)++reach100;
                if(senescence::roll(43,id,age)<senescence::risk(age))break;
            }
        }
        check(reach80>46000&&reach80<49000&&reach90>11000&&reach90<13000&&
              reach100>250&&reach100<500,"cohort survival agrees with curve");
        std::cout<<"PASS: annual senescence, founder exemption, replay and archive; cohort "
                 <<"age80="<<reach80<<" age90="<<reach90<<" age100="<<reach100<<'\n';
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;
    }
}
