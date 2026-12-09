#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#include "../core/ecology.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        Citizen a{};a.id=3;a.birth_tick=1;a.hunger=100;
        const auto adult=20*ticks_per_year+1;
        for(unsigned i=0;i<59;++i)deprivation::update(a,false,adult+i,false);
        check(a.health==100&&a.food_exposure==5900,"food exposure accumulates");
        check(deprivation::update(a,false,adult+59,false)==DeathCause::starvation&&a.health==99,"food injury");
        a.hunger=0;a.thirst=100;
        for(unsigned i=0;i<5;++i)deprivation::update(a,false,adult+i,false);
        check(a.health==99,"water exposure accumulates");
        check(deprivation::update(a,false,adult+5,false)==DeathCause::dehydration&&a.health==98,"distinct water injury");
        a.thirst=0;
        for(unsigned i=0;i<11;++i)deprivation::update(a,false,adult+i,false);
        check(a.health==98,"no instant healing");
        deprivation::update(a,false,adult+11,false);
        check(a.health==99&&a.recovery_ticks==0,"elapsed recovery");
        // Twenty reserved wound points: heal unrelated loss, not the wound.
        Citizen wounded{};wounded.id=3;wounded.birth_tick=1;wounded.health=79;
        for(unsigned i=0;i<24;++i)deprivation::update(wounded,false,adult+i,false,80);
        check(wounded.health==80&&!wounded.recovery_ticks,"ordinary recovery stops at wound ceiling");
        wounded.health=90;
        deprivation::update(wounded,false,adult,false,80);
        check(wounded.health==90,"ceiling never causes damage");
        wounded.health=1;wounded.thirst=100;wounded.water_exposure=500;
        check(deprivation::update(wounded,false,adult,false,80)==DeathCause::dehydration&&
              !wounded.health,"wound ceiling never suppresses lethal deprivation");
        a.hunger=100;a.food_exposure=5900;a.health=1;
        check(deprivation::update(a,false,adult,false)==DeathCause::starvation&&!a.health,"mortal injury lethal");
        a.id=1;a.health=1;a.food_exposure=5900;
        deprivation::update(a,true,adult,false);check(a.health==1,"founder floor only");
        Citizen infant{};infant.id=3;infant.birth_tick=1;
        check(deprivation::exposure_rate(infant,2)==400,"infant vulnerability");
        check(deprivation::exposure_rate(infant,3*ticks_per_year)==200,"child vulnerability");
        a.constitution=0;check(deprivation::exposure_rate(a,adult)==125,"low constitution");
        a.constitution=100;check(deprivation::exposure_rate(a,adult)==75,"high constitution");
        a.constitution=50;check(deprivation::exposure_rate(a,adult)==100,"neutral");
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=adult;auto& c=w->descendants[0];
        c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;c.health=1;
        c.hunger=100;c.thirst=100;c.food_exposure=0;c.water_exposure=500;
        w->descendant_count=1;w->next_citizen_id=4;
        update_mortality(*w);
        check(w->archive_count==1&&w->descendant_count==0&&w->archive[0].cause==DeathCause::dehydration,"actual lethal pulse attribution");
        // The real mortality owner must also stop the shelter recovery callback.
        auto probe=std::make_unique<World>();initialize(*probe,42);
        probe->tick=adult;probe->descendant_count=1;probe->next_citizen_id=4;
        auto& patient=probe->descendants[0];patient.id=3;patient.parent1=1;patient.parent2=2;
        patient.birth_tick=1;patient.health=79;patient.recovery_ticks=11;
        unsigned bonuses=0;
        const auto bonus=[&](Citizen& c) noexcept {++bonuses;++c.health;};
        const auto ceiling=[](const Citizen&) noexcept {return 80u;};
        check(update_mortality(*probe,bonus,ExistingOldAge{},true,nullptr,ceiling)&&
              patient.health==80&&!bonuses,"no bonus beyond wound ceiling");
        patient.health=77;patient.recovery_ticks=11;
        check(update_mortality(*probe,bonus,ExistingOldAge{},true,nullptr,ceiling)&&
              patient.health==79&&bonuses==1,"shelter can heal unrelated damage");
        auto& p=w->founders[0];auto& q=w->founders[1];
        p.constitution=80;q.constitution=60;deliver(*w,p,q);
        const auto& born=w->descendant_count?w->descendants[0]:w->archive[w->archive_count-1].citizen;
        check(born.constitution==capability::inherited_score(42,4,80,60,capability::constitution_domain),"actual constitution inheritance");
        a.food_exposure=6000;check(!valid_agent(a),"invalid exposure rejected");
        std::cout<<"PASS exposure clocks, age, constitution, recovery, lethal attribution\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
