#include "trusted_population.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        World w{};initialize(w,43);
        detail::TrustedPopulation cache{};
        auto equal=[&](){return cache(w)==valid_population(w);};
        check(equal()&&cache(w),"initial empty world");
        ++w.tick;
        auto& child=w.descendants[0];
        child=Citizen{};child.id=3;child.parent1=1;child.parent2=2;
        child.birth_tick=w.tick;w.descendant_count=1;w.next_citizen_id=4;
        check(equal()&&cache(w),"new birth forces complete audit");
        child.health=101;
        check(equal()&&!cache(w),"live state still checked");
        child.health=100;
        check(equal()&&cache(w),"valid live state");
        w.tick=80*ticks_per_year;
        w.archive[0]={child,w.tick,DeathCause::old_age};
        w.archive_count=1;w.descendant_count=0;child=Citizen{};
        check(equal()&&cache(w),"death forces complete audit");
        ++w.tick;
        check(equal()&&cache(w),"unchanged immutable history");
        // A newly invalid terminal record must fail the full topology audit.
        auto& next=w.descendants[0];next=Citizen{};next.id=4;
        next.parent1=1;next.parent2=2;next.birth_tick=w.tick;
        w.descendant_count=1;w.next_citizen_id=5;
        w.archive[0].citizen.health=0;
        check(equal()&&!cache(w),"new topology detects invalid history");
        w.archive[0].citizen.health=100;
        check(equal()&&cache(w),"retry uses complete audit");
        next.id=3;
        check(equal()&&!cache(w),"cached identity mismatch detected");
        std::cout<<"PASS trusted archive cache, birth/death boundaries and live validation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
