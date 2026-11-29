#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_FATIGUE_PROBE
#include "../core/ecology.hpp"
#include "../core/discovery.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        check(maturity_quarters(a,0)==4,"adult founders");
        for(auto id:{3u,4u,5u,100u}){
            const auto roll=capability::founding_score(42,id,capability::strength_domain);
            check(roll==capability::inherited_score(42,id,0,0,capability::strength_domain)&&
                  roll==capability::inherited_score(42,id,100,100,capability::strength_domain),
                  "independent birth roll");
        }
        w->tick=100;deliver(*w,a,b);
        const auto& born=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(born.strength==capability::founding_score(42,3,capability::strength_domain),"actual birth roll");
        Citizen c{};c.id=3;c.birth_tick=1;
        c.strength=c.endurance=c.perception=c.constitution=c.intelligence=84;
        const auto child=1+2*ticks_per_year,teen=1+12*ticks_per_year,adult=1+18*ticks_per_year;
        check(developed_score(c,84,1)==21&&developed_score(c,84,child-1)==21,"infant quarter");
        check(developed_score(c,84,child)==42&&developed_score(c,84,teen-1)==42,"child half");
        check(developed_score(c,84,teen)==63&&developed_score(c,84,adult-1)==63,"teen three quarters");
        check(developed_score(c,84,adult)==84&&developed_score(c,84,1+60*ticks_per_year)==84,"adult full");
        check(portable::food_capacity(c,teen)==2&&portable::food_capacity(c,adult)==3,"actual carrying maturity");
        check(awareness_radius(c,child)<awareness_radius(c,adult),"actual awareness maturity");
        c.personality.fill(50);
        check(discovery::chance(c,discovery::fire,child)<discovery::chance(c,discovery::fire,adult),"research odds maturity");
        c.constitution=50;
        check(deprivation::exposure_rate(c,1)==400&&deprivation::exposure_rate(c,adult)==100,"neutral age vulnerability unchanged");
        c.constitution=84;
        check(deprivation::exposure_rate(c,1)<400&&deprivation::exposure_rate(c,adult)<100,"constitution advantage at both ages");
        check(c.strength==84&&c.endurance==84&&c.perception==84&&c.intelligence==84,"potential unchanged");
        std::cout<<"PASS RPG birth rolls, exact life-stage boundaries and real capability maturity\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
