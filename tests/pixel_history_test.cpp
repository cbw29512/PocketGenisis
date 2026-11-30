#include "../tools/lab_hall.hpp"
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
int main(){
    try{
        auto w=std::make_unique<World>();w->seed=43;w->tick=100*ticks_per_year;
        w->founders[0].id=1;w->founders[1].id=2;
        lab::identity::Registry names(w->seed);
        names.add(w->founders[0]);names.add(w->founders[1]);
        unsigned juniors=0;
        for(unsigned id=3;id<=258;++id){
            Citizen c{};c.id=id;
            c.parent1=id<=4?1:id-2;c.parent2=id<=4?2:id-1;
            names.add(c);
            const auto& n=names.get(id);
            if(n.namesake){
                check(n.namesake==c.parent1||n.namesake==c.parent2,"actual parent");
                check(n.given==names.get(n.namesake).given,"inherited given name");
                ++juniors;
            }
            check(names.display(id).find("#"+std::to_string(id))!=std::string::npos,"stable ID suffix");
        }
        check(juniors>0&&juniors<40,"occasional naming");
        // Complete small genealogy reconstructed independently, including death.
        w->descendant_count=1;w->archive_count=1;w->next_citizen_id=5;
        auto& live=w->descendants[0];live.id=3;live.parent1=1;live.parent2=2;
        live.birth_tick=60*ticks_per_year;
        auto& dead=w->archive[0];dead.citizen.id=4;
        dead.citizen.parent1=1;dead.citizen.parent2=2;
        dead.citizen.birth_tick=10*ticks_per_year;dead.death_tick=90*ticks_per_year;
        lab::identity::Registry rebuilt(w->seed);rebuilt.rebuild(*w);
        check(rebuilt.display(3)==names.display(3)&&rebuilt.display(4)==names.display(4),"stable reconstruction");
        discovery::State research{};research.first[discovery::fire]={120,1};
        std::ostringstream out;lab::hall::snapshot(out,*w,research,rebuilt);
        check(out.str().find("first_discovery,1,Aven #1,120,,Fire")!=std::string::npos,"real discoverer");
        check(out.str().find("oldest_living_mortal,3,")!=std::string::npos,"oldest living");
        check(out.str().find("longest_completed_lifespan,4,")!=std::string::npos,"completed lifespan");
        lab::hall::Record best{};lab::hall::consider(best,w->founders[0],w->tick);
        check(!best.id,"immortals excluded");
        lab::hall::consider(best,dead.citizen,dead.death_tick);
        Citizen tie=dead.citizen;tie.id=3;
        lab::hall::consider(best,tie,dead.death_tick);
        check(best.id==3,"stable tie break");
        std::cout<<"PASS: named families, deterministic Juniors and historical achievements\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
