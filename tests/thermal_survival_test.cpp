#define PG_LAB_THERMAL_EXPERIMENT
#define PG_GARDEN_SANCTUARY_PROBE
#define PG_AGE_NUTRITION_PROBE
#define PG_DAILY_SUBSISTENCE_PROBE
#define PG_INFANT_CARE_PROBE
#define PG_CARE_TRIAGE_PROBE
#define PG_FATIGUE_PROBE
#include "../core/survival.hpp"
#include <iostream>
#include <limits>
#include <stdexcept>

using namespace genesis;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static_assert(thermal::evaluate({220,false,false}).heat==0);
static_assert(thermal::evaluate({280,false,false}).heat==40);
static_assert(thermal::evaluate({-50,true,false}).cold>thermal::evaluate({-50,false,false}).cold);
static_assert(thermal::evaluate({-400,true,true}).cold==0);
static_assert(thermal::evaluate({std::numeric_limits<int>::min(),true,false}).cold==100);
static_assert(thermal::evaluate({std::numeric_limits<int>::max(),false,false}).heat==100);
int main(){
    try{
        World w{};initialize(w,42);
        terrain_probe::State terrain{};
        regional_weather::Cache weather{w.seed};
        const founder_policy::Sanctuary garden{0,0,1,1,founder_policy::Phase::founding};
        const thermal::Context context{terrain,weather,garden};
        Citizen cold{};cold.id=3;cold.x=1;cold.y=0;
        Citizen hot=cold;hot.x=50;hot.y=29;
        const auto rng=w.streams[decisions].state;
        check(thermal::at(w,cold).cold==0,"disabled experiment changed needs");
        {
            const thermal::Scope scope{w,context};
            w.tick=20*ticks_per_year;
            check(thermal::at(w,cold).cold>0,"cold tile ignored");
            check(thermal::at(w,hot).heat>0,"hot tile ignored");
            Citizen inside=cold;inside.x=0;
            check(thermal::at(w,inside).cold==0&&thermal::at(w,inside).heat==0,
                  "Eden received thermal stress");
            // Compare the same identities, baseline demands and tick phases.
            unsigned cold_extra=0,hot_extra=0;
            for(unsigned n=0;n<600;++n,++w.tick){
                auto a=cold,b=hot;auto control_a=a,control_b=b;
                accrue_needs(w,a);accrue_needs(w,b);
                accrue_needs(control_a,w.tick);accrue_needs(control_b,w.tick);
                check(a.hunger>=control_a.hunger&&b.thirst>=control_b.thirst,
                      "thermal modifier reduced ordinary demand");
                cold_extra+=a.hunger-control_a.hunger;
                hot_extra+=b.thirst-control_b.thirst;
            }
            check(cold_extra>0&&hot_extra>0,"actual demand accrual ignored climate");
            // Infants use the same world-aware accrual before caregiver ranking.
            w.descendant_count=1;w.next_citizen_id=4;
            auto& infant=w.descendants[0];infant=cold;
            infant.birth_tick=w.tick-1;
            auto expected=infant;
            accrue_needs(w,expected);
            (void)prepare_care(w,false,&garden);
            check(infant.hunger==expected.hunger&&infant.thirst==expected.thirst,
                  "dependent thermal needs were skipped or charged twice");
            infant.hunger=100;infant.thirst=100;
            infant.x=0;
            (void)prepare_care(w,false,&garden);
            check(infant.hunger==0&&infant.thirst==0,"Eden infant lost abundance");
            cold.fatigue=100;cold.rest_intent=0;
            thermal::accrue_fatigue(w,cold);
            check(cold.fatigue==100&&cold.rest_intent==1,"fatigue saturation or rest threshold changed");
        }
        check(!w.thermal_context,"borrowed thermal context escaped transaction");
        check(w.streams[decisions].state==rng,"thermal exposure consumed simulation RNG");
        unsigned pulses=0;
        for(unsigned n=0;n<thermal::fatigue_period;++n)
            pulses+=thermal::fatigue_pulse({100,0},n,17);
        check(pulses==100,"fractional fatigue pulse lost demand");
        std::cout<<"PASS thermal exposure, shared needs, fatigue and sanctuary\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL thermal survival: "<<e.what()<<'\n';return 1;
    }
}
