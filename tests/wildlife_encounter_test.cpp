#define PG_WILDLIFE_BUDGET_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_WILDLIFE_AGE_PROBE
#define PG_WILDLIFE_CAUSE_EVIDENCE
#define PG_WILDLIFE_ENCOUNTER_PROBE
#include "wildlife.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
using namespace genesis::wildlife;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        unsigned rare=0,common=0;
        for(unsigned seed=0;seed<4096;++seed){
            WildlifeTile a{},b{};Totals x{},y{};
            a.count[deer]=1;b.count[rabbit]=32;
            a.food_reserve[deer]=12;a.young[deer]=1;
            Rng ra{seed},rb{seed};unsigned ax=1,bx=1;
            const auto f=budget::encounter::hunt(a,1,x,ax,ra);
            const auto g=budget::encounter::hunt(b,1,y,bx,rb);
            check(!ax&&!bx&&x.hunt_attempts==1&&y.hunt_attempts==1,"one attempt");
            check(x.predation==1u-a.count[deer]&&y.predation==32u-b.count[rabbit],"actual kills");
            check(x.hunt_energy==f+x.hunt_unused&&y.hunt_energy==g+y.hunt_unused,"meat accounting");
            check(x.deaths==x.predation&&x.by_species[deer].predation==x.predation,"death accounting");
            if(f)check(!a.food_reserve[deer]&&!a.young[deer],"removal clears condition and age");
            rare+=f;common+=g;
        }
        check(rare>250&&rare<700&&common>2900&&common<3600,"density-dependent capture rate");
        WildlifeTile t{};Totals out{};Rng rng{42};unsigned attempts=2;
        check(!budget::encounter::hunt(t,8,out,attempts,rng)&&attempts==2,"no prey no hunt");
        t.count[deer]=4;attempts=0;
        check(!budget::encounter::hunt(t,8,out,attempts,rng)&&t.count[deer]==4,"exhausted time budget");
        std::cout<<"PASS: bounded encounters, rare prey, exact deaths, age and energy accounting\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
