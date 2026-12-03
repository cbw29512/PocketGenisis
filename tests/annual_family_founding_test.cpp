#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(1),"admitted world");
        // Use the actual full profile, real survival and conception, not a
        // manufactured adult fixture. Stop after the first recorded birth.
        constexpr auto limit=2*ticks_per_year;
        while(sim->state().world.next_citizen_id==3&&sim->state().world.tick<limit)
            check(world_step::step(*sim,ticks_per_year),"integrated founding tick");
        const auto& w=sim->state().world;
        check(w.next_citizen_id>3,"founder-only world must reach first delivery");
        check(w.descendant_count+w.archive_count==w.next_citizen_id-3,
              "birth and archive identities reconcile");
        check(integrated::valid(sim->state()),"integrated state after delivery");
        std::cout<<"PASS full-lab founding delivery tick="<<w.tick<<'\n';
        return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
