#define PG_HOUSING_PROBE
#define PG_AGRICULTURE_PROBE
#define PG_IRRIGATION_PROBE
#define PG_MULTI_FIELD_PROBE
#define PG_CROP_LOSS_PROBE
#define PG_LIVESTOCK_PROBE
#include "livestock_integration.hpp"
#include "natural_balance_mortality.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace nb=natural_balance_mortality;
static void check(bool ok,const char* message){
    if(!ok)throw std::runtime_error(message);
}
struct LabPolicy {
    unsigned median;
    bool operator()(const World& w,const Citizen& c) const noexcept {
        return nb::due(w.seed,c.id,c.birth_tick,w.tick,ticks_per_year,
                       median,c.health!=0);
    }
};
static void run(std::uint64_t seed,unsigned median,bool survives){
    auto w=std::make_unique<World>();
    auto wild=std::make_unique<wildlife::Wildlife>();
    initialize(*w,seed);wildlife::initialize(*wild,seed);
    w->tick=80*ticks_per_year;
    w->descendant_count=1;w->next_citizen_id=4;
    auto& c=w->descendants[0];
    c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;
    c.x=width/2;c.y=height/2;c.lifespan_years=60;
    c.purpose=Purpose::gatherer;
    check(valid_population(*w),"initial population");
    discovery::State knowledge{};construction::State sites{};
    storage::State reserve{};cooking::State cooked{};shelter::State sheltered{};
    settlement::State home{};multi_field::State farms{};irrigation::State water{};
    wildlife::Totals ecology{};livestock::State animals{};Production p{};
    discovery::Event re{};construction::Event ce{};
    const auto initial=wildlife::population(*wild);
    // Inject only in this disposable test. No live firmware selector.
    check(livestock::step_with_renewal(*w,knowledge,sites,reserve,cooked,
        sheltered,home,farms,water,*wild,ecology,animals,p,re,ce,60,
        agriculture::Renewal{sites},nullptr,false,nullptr,nullptr,
        valid_population,LabPolicy{median}),"integrated economic tick");
    check(w->tick==80*ticks_per_year+1,"single authoritative tick");
    check(w->descendant_count==unsigned(survives)&&
          w->archive_count==unsigned(!survives),"natural survival outcome");
    if(!survives)check(w->archive[0].citizen.id==3&&
        w->archive[0].cause==DeathCause::old_age,"archive cause");
    check(valid_population(*w)&&wildlife::valid(*wild)&&
        livestock::valid(animals)&&multi_field::valid(farms)&&
        storage::valid(reserve),"integrated ledgers");
    check(initial+ecology.births==wildlife::population(*wild)+
        ecology.deaths+livestock::captures(animals),"wildlife conservation");
}
int main(){
    try{
        std::uint64_t seed=1;
        while(seed<10000&&(nb::roll(seed,3,80)<nb::risk(80,80)||
              nb::roll(seed,3,80)>=nb::risk(80,45)))++seed;
        check(seed<10000,"controlled seed");
        run(seed,45,false);run(seed,80,true);run(seed,80,true);
        std::cout<<"PASS natural balance policy through integrated economy\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
