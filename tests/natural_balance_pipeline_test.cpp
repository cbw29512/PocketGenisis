#include "mortality.hpp"
#include "natural_balance_mortality.hpp"
#include <iostream>
#include <stdexcept>

using namespace genesis;
namespace nb=genesis::natural_balance_mortality;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static Citizen person(std::uint64_t id,std::uint64_t birth){
    Citizen c{};c.id=id;c.birth_tick=birth;c.parent1=1;c.parent2=2;
    c.lifespan_years=60;return c;
}
// Controlled fixture only: these are injected medians, not discovered tech.
// No production caller uses this policy until replay and access are qualified.
struct FixturePolicy {
    bool operator()(const World& w,const Citizen& c) const noexcept {
        const unsigned median=c.x==0?45u:80u;
        return nb::due(w.seed,c.id,c.birth_tick,w.tick,ticks_per_year,
                       median,c.health!=0);
    }
};
int main(){
    try {
        World w{};initialize(w,43);
        const std::uint64_t age=80;
        w.tick=1+age*ticks_per_year;
        std::uint64_t id=3;
        while(id<10000&&(nb::roll(w.seed,id,age)<nb::risk(age,80)||
              nb::roll(w.seed,id,age)>=nb::risk(age,45)))++id;
        check(id<10000,"find controlled technology threshold fixture");
        // Identical seed, ID and birthday: only accessible median changes.
        w.descendant_count=1;w.next_citizen_id=id+1;
        w.descendants[0]=person(id,1);w.descendants[0].x=1;
        const auto candidate=w.descendants[0];
        const auto streams=w.streams;
        update_mortality(w,NoRecoveryBonus{},FixturePolicy{});
        check(w.descendant_count==1&&w.archive_count==0,
              "higher median survives beyond assigned legacy lifespan");
        for(std::size_t i=0;i<streams.size();++i)
            check(streams[i].state==w.streams[i].state,"shared RNG unchanged");
        w.descendants[0]=candidate;w.descendants[0].x=0;
        update_mortality(w,NoRecoveryBonus{},FixturePolicy{});
        check(w.descendant_count==0&&w.archive_count==1,"lower median archives");
        check(w.archive[0].citizen.id==id&&w.archive[0].cause==DeathCause::old_age&&
              w.archive[0].death_tick==w.tick,"old age archive provenance");
        // External death takes priority at an otherwise fatal birthday.
        w.descendant_count=1;w.descendants[0]=candidate;w.descendants[0].id=id+1;
        w.descendants[0].health=1;w.descendants[0].thirst=100;
        w.next_citizen_id=id+2;
        unsigned called=0;
        const auto fatal=[&](const World&,const Citizen&) noexcept {++called;return true;};
        for(auto& f:w.founders){f.health=1;f.thirst=100;}
        update_mortality(w,NoRecoveryBonus{},fatal);
        check(called==0&&w.archive_count==2&&w.descendant_count==0,
              "no duplicate natural roll after external death");
        check(w.archive[1].cause==DeathCause::dehydration,"external cause preserved");
        check(w.founders[0].health==1&&w.founders[1].health==1,"founder immunity");
        // No birthday roll between annual checks, even with a legacy age of 60.
        w.tick+=1;w.descendant_count=1;w.descendants[0]=person(id+2,1);
        w.next_citizen_id=id+3;
        update_mortality(w,NoRecoveryBonus{},FixturePolicy{});
        check(w.descendant_count==1&&w.archive_count==2,"annual cadence");
        std::cout<<"PASS natural balance mortality pipeline fixture\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
