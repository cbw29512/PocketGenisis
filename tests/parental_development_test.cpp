#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_PARENTAL_DEVELOPMENT_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#include "../core/ecology.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        a.strength=b.strength=100;a.endurance=b.endurance=50;
        a.constitution=b.constitution=0;
        w->tick=100;deliver(*w,a,b);
        const auto& born=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(born.strength==capability::founding_score(42,3,capability::strength_domain),"raw independent roll");
        check(born.parental_aptitude[unsigned(Capability::strength)]==5&&
              born.parental_aptitude[unsigned(Capability::constitution)]==-5&&
              born.parental_aptitude[unsigned(Capability::endurance)]==0,"bounded parental influence");
        Citizen c{};c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;
        c.x=a.x;c.y=a.y;c.hunger=24;c.endurance=80;c.constitution=60;
        c.childhood_meals=1023;
        a.health=100;a.hunger=a.thirst=0;a.action=Action::idle;
        auto& t=w->tiles[std::size_t(a.y)*width+a.x];
        t.food=0;
        check(!give_care(*w,a,&c)&&c.childhood_meals==1023,"failed care earns nothing");
        t.food=2;
        check(give_care(*w,a,&c)&&c.childhood_meals==1024&&t.food==1,"paid meal development");
        check(c.endurance==80&&c.constitution==60,"raw unchanged");
        check(adjusted_potential(c,c.endurance,Capability::endurance)==81,"earned bounded development");
        check(effective_score(c,c.endurance,1+18*ticks_per_year,Capability::endurance)==81,"adult effective score");
        check(effective_score(c,c.endurance,1+2*ticks_per_year,Capability::endurance)==40,"child maturity");
        c.childhood_meals=4096;c.action=Action::idle;c.hunger=24;a.action=Action::idle;
        check(give_care(*w,a,&c)&&c.childhood_meals==4096&&t.food==0,"cap without free food");
        check(adjusted_potential(c,80,Capability::endurance)==84,"maximum nurture");
        c.childhood_meals=4097;check(!valid_agent(c),"reject corrupt counter");
        std::cout<<"PASS immutable RPG rolls, bounded parental aptitude and paid care development\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
