#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_WORLD_EVENT_SPECTRUM_PROBE
#include "terrain_renewal.hpp"
#include "world_event_spectrum_effects.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace s=event_spectrum;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        unsigned supported=0,reserved=0,neutral=0;
        for(unsigned f=1;f<=1000;++f){
            const auto m=s::modifier(f);
            if(m.effect==s::Effect::neutral)++neutral;
            else if(m.effect==s::Effect::reserved)++reserved;
            else {++supported;check(m.duration_years==1,"whole year modifier");}
        }
        check(supported==68&&neutral==800&&reserved==132,"exact effect mapping coverage");
        check(s::modifier(594).duration_years==0&&s::modifier(596).duration_years==0,
              "folklore never modifies the world");
        check(s::modifier(1).effect==s::Effect::reserved&&s::modifier(1000).effect==s::Effect::reserved,
              "catastrophes and artifacts require real transactions");
        auto event=s::classify(993);event.year=1;event.tick=100;
        check(s::active_rates(event,99).food==100&&s::active_rates(event,100).food==105&&
              s::active_rates(event,100+ticks_per_year-1).water==105&&
              s::active_rates(event,100+ticks_per_year).water==100,"exact start and cross-year expiry");
        auto bad=event;bad.band=s::Band::neutral;
        check(s::active_rates(bad,100).food==100,"invalid proposal cannot activate");
        for(unsigned face=12;face<=100;face+=15){
            check(s::modifier(face).rates.water==95,"dry-well recharge mapping");
            check(s::modifier(face+5).rates.fish_births==95,"empty-net recruitment mapping");
        }
        const auto good=s::active_rates(event,100);
        const annual_world::Rates baseline{};
        auto terrain=std::make_unique<terrain_probe::State>();
        auto wild=std::make_unique<wildlife::Wildlife>();
        terrain->cells[0].biome=terrain_probe::Biome::forest;
        construction::State sites{};
        const terrain_renewal::Policy normal{*terrain,{sites},*wild,nullptr,&baseline};
        const terrain_renewal::Policy favorable{*terrain,{sites},*wild,nullptr,&good};
        const auto dry=s::modifier(12).rates;
        const terrain_renewal::Policy adverse{*terrain,{sites},*wild,nullptr,&dry};
        Production ordinary{},boosted{},reduced{};
        for(unsigned n=1;n<=10000;++n){
            Tile a{},b{},c{};
            terrain_renewal::renew_tile(a,ordinary,0,n*60,2,3,1,normal);
            terrain_renewal::renew_tile(b,boosted,0,n*60,2,3,1,favorable);
            terrain_renewal::renew_tile(c,reduced,0,n*60,2,3,1,adverse);
        }
        check(ordinary.food>0&&boosted.food>ordinary.food&&boosted.water>ordinary.water&&
              boosted.wood>ordinary.wood,"actual renewal transaction benefits");
        check(reduced.water<ordinary.water&&reduced.food==ordinary.food&&
              reduced.wood==ordinary.wood,"adverse recharge affects only water production");
        Tile zero{};Production none{};
        terrain_renewal::renew_tile(zero,none,0,120,0,0,0,favorable);
        check(!zero.food&&!zero.water&&!zero.wood&&!none.food&&!none.water&&!none.wood,
              "no base production means no bonus stock");
        wild->developed[0]=true;
        Tile built{};Production built_output{};
        terrain_renewal::renew_tile(built,built_output,0,120,2,3,1,favorable);
        check(!built.wood&&!built_output.wood,"developed land still suppresses wood renewal");
        const auto ecology=s::modifier(997).rates;
        check(!annual_world::recruitment(0,ecology.fish_births,100,0,0)&&
              !annual_world::recruitment(0,ecology.wild_births,100,0,1),
              "no recruitment request cannot become births");
        std::cout<<"SPECTRUM_EFFECTS mapped="<<supported<<" neutral="<<neutral<<" reserved="<<reserved
                 <<" food="<<ordinary.food<<":"<<boosted.food
                 <<" water="<<ordinary.water<<":"<<boosted.water
                 <<" wood="<<ordinary.wood<<":"<<boosted.wood<<"\n";
        std::cout<<"PASS real renewal fixture, expiration, reserved effects and zero-input guards\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
