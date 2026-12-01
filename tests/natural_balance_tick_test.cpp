#include "ecology.hpp"
#include "natural_balance_mortality.hpp"
#include <iostream>
#include <stdexcept>

using namespace genesis;
namespace nb=genesis::natural_balance_mortality;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

// Lab-only injected median. This is not a global technology switch.
struct BirthdayPolicy {
    unsigned median;
    bool operator()(const World& w,const Citizen& c) const noexcept {
        return nb::due(w.seed,c.id,c.birth_tick,w.tick,ticks_per_year,
                       median,c.health!=0);
    }
};
static void prepare(World& w,std::uint64_t seed){
    initialize(w,seed);
    w.tick=80*ticks_per_year;
    w.descendant_count=1;w.next_citizen_id=4;
    auto& c=w.descendants[0];
    c.id=3;c.parent1=1;c.parent2=2;c.birth_tick=1;
    c.x=width/2;c.y=height/2;c.lifespan_years=60;
    c.purpose=Purpose::gatherer;
    check(valid_population(w),"valid fixture");
}
static void test_tick(std::uint64_t seed,unsigned median,bool survive){
    World w{};prepare(w,seed);
    Production p{};
    unsigned phases=0;
    const auto observe=[&](TickPhase phase) noexcept {
        if(static_cast<unsigned>(phase)==phases)++phases;
    };
    check(detail::step_world_observed(w,p,valid_population,observe,
        NoDiscretionaryWork{},NoReserveFood{},NoRecoveryBonus{},
        NaturalFoodRenewal{},BirthdayPolicy{median}),"authoritative tick");
    check(phases==static_cast<unsigned>(TickPhase::count),"phase ordering");
    check(w.tick==80*ticks_per_year+1,"one tick");
    check(w.descendant_count==unsigned(survive),"conditional survival");
    check(w.archive_count==unsigned(!survive),"one death at most");
    if(!survive)check(w.archive[0].citizen.id==3&&
        w.archive[0].cause==DeathCause::old_age&&
        w.archive[0].death_tick==w.tick,"natural death provenance");
    check(valid_population(w),"valid resulting population");
}
int main(){
    try{
        std::uint64_t seed=1;
        while(seed<10000&&(nb::roll(seed,3,80)<nb::risk(80,80)||
              nb::roll(seed,3,80)>=nb::risk(80,45)))++seed;
        check(seed<10000,"controlled seed");
        test_tick(seed,45,false);
        test_tick(seed,80,true);
        test_tick(seed,80,true); // deterministic repeat
        World legacy{};prepare(legacy,seed);Production p{};
        check(step_world(legacy,p)&&legacy.archive_count==1&&
              legacy.archive[0].cause==DeathCause::old_age,"legacy path unchanged");
        std::cout<<"PASS full core tick mortality policy, phase order and legacy default\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
