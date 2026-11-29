#define PG_MORTAL_APTITUDE_PROBE
#include "../core/ecology.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        World w{};initialize(w,42);
        check(aptitude::mortal_roll(w.seed,1)==aptitude::Stats{}&&
              aptitude::mortal_roll(w.seed,2)==aptitude::Stats{},"founders statless");
        check(adult_inclination(w.founders[0],w.seed)==choose_purpose(w.founders[0]),"founder policy unchanged");
        w.tick=gestation_ticks+1;
        deliver(w,w.founders[0],w.founders[1]);
        const auto* child=live_citizen(w,3);
        check(w.next_citizen_id==4,"birth identity assigned");
        const auto stats=aptitude::mortal_roll(w.seed,3);
        check(aptitude::valid(stats),"mortal receives valid attributes");
        // Controlled independent maturation fixture; no claim of survival to adulthood.
        Citizen adult{};adult.id=3;adult.birth_tick=1;adult.parent1=1;adult.parent2=2;adult.personality.fill(50);
        w.descendant_count=1;w.descendants[0]=adult;w.tick=1+18*ticks_per_year;
        w.pregnancy_count=0;w.pregnancies.fill(Pregnancy{});
        const auto before=w.streams[decisions].state;
        update_lifecycle(w);
        check(w.descendants[0].purpose==adult_inclination(adult,w.seed),"actual maturation uses aptitude");
        check(w.streams[decisions].state==before,"independent preference draw");
        check(aptitude::mortal_roll(w.seed,3)==stats,"attributes persist by immutable identity");
        if(child)check(child->id==3,"live slot identity");
        std::cout<<"PASS statless founders, birth attributes, adult inclination and replay\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
