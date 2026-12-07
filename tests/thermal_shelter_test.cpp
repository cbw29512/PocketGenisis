#define PG_LAB_THERMAL_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
static_assert(thermal::sheltered({100,100},100).cold==40);
static_assert(thermal::sheltered({100,100},100).heat==65);
static_assert(thermal::sheltered({100,100},50).cold==70);
static_assert(thermal::sheltered({100,100},0).cold==100);
int main(){
    try{
        auto world=std::make_unique<World>();
        auto& w=*world;initialize(w,42);w.tick=20*ticks_per_year;
        w.descendant_count=3;w.next_citizen_id=6;
        for(unsigned n=0;n<3;++n){
            auto& c=w.descendants[n];c=Citizen{};c.id=3+n;
            c.health=100;c.birth_tick=0;c.x=1;c.y=0;c.action=Action::rest;
        }
        auto& a=w.descendants[0];auto& b=w.descendants[1];auto& visitor=w.descendants[2];
        construction::State sites{};
        infrastructure::Shelters conditions{};
        housing::State residences{};
        const auto slot=unsigned(construction::hut);
        auto& hut=sites.sites[slot];
        hut.stage=construction::Stage::complete;hut.tile=1;hut.finished=w.tick;
        check(infrastructure::initialize(conditions[slot],hut),"initialize paid-hut fixture");
        check(housing::admit(w,sites,conditions,residences,slot,a),"first resident");
        check(housing::admit(w,sites,conditions,residences,slot,b),"second resident");
        check(!housing::admit(w,sites,conditions,residences,slot,visitor),"bed capacity bypass");
        b.action=Action::idle;
        const auto full=thermal::capture_shelters(w,sites,conditions,residences);
        check(full.count==1&&full.view().condition_at(a,1)==100,"resting resident not protected");
        check(full.view().condition_at(b,1)==0,"bed ownership alone granted protection");
        check(full.view().condition_at(visitor,1)==0,"unhoused visitor granted protection");
        terrain_probe::State terrain{};
        regional_weather::Cache weather{w.seed};
        const founder_policy::Sanctuary garden{0,0,1,1,founder_policy::Phase::founding};
        {
            const thermal::Context context{terrain,weather,garden,full.view()};
            const thermal::Scope scope{w,context};
            const auto exposed=thermal::at(w,visitor);
            const auto protected_stress=thermal::at(w,a);
            check(exposed.cold>0&&protected_stress.cold<exposed.cold,"protection not applied to exposure");
            a.x=2;
            check(thermal::at(w,a).cold==thermal::at(w,visitor).cold,"protection followed resident outdoors");
            a.x=1;
            // Care resets action after the start-of-tick sample; do not lose
            // protection merely because the same need transaction resets it.
            a.action=Action::idle;
            check(thermal::at(w,a).cold==protected_stress.cold,"snapshot changed during accrual");
        }
        check(!w.thermal_context,"borrowed context leaked");
        a.action=Action::rest;
        w.tick+=50*infrastructure::wear_interval;
        check(infrastructure::age(conditions[slot],hut,w.tick),"shelter wear");
        const auto worn=thermal::capture_shelters(w,sites,conditions,residences);
        check(worn.view().condition_at(a,1)==50,"condition did not reduce protection");
        w.tick+=50*infrastructure::wear_interval;
        check(infrastructure::age(conditions[slot],hut,w.tick),"shelter ruin");
        check(thermal::capture_shelters(w,sites,conditions,residences).count==0,"ruin granted shelter");
        // No artificial per-level benefit: the existing statistical modifier
        // stays separate from deterministic physical attenuation.
        static_assert(probability::ordinary_level(5).benefit==50);
        static_assert(probability::ordinary_level(5).counterweight==25);
        std::cout<<"PASS thermal shelter capacity, location, rest, wear and statistical contract\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL thermal shelter: "<<e.what()<<'\n';return 1;
    }
}
