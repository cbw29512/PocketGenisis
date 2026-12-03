#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_economy_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace c=genesis::storage::lab_economy;
static void check(bool ok,const char* why){
    if(!ok)throw std::runtime_error(why);
}
template<class F>static void rejects(F f,const char* why){
    try{f();}catch(const std::exception&){return;}
    throw std::runtime_error(why);
}
int main(){
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(41),"economy fixture founding rejected");
        for(unsigned i=0;i<12;++i)check(sim->step(60),"economy fixture step failed");
        const auto bytes=c::encode(sim->state());
        auto snapshot=c::decode(bytes,sim->state().world);
        auto restored=std::make_unique<integrated::State>();
        restored->world=sim->state().world;
        c::install(*restored,*snapshot);
        check(c::encode(*restored)==bytes,"economy component did not round-trip");
        auto damaged=bytes;damaged.back()^=1;
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "economy CRC corruption accepted");
        damaged=bytes;damaged.pop_back();
        rejects([&]{(void)c::decode(damaged,sim->state().world);},
                "truncated economy component accepted");
        auto foreign=std::make_unique<World>(sim->state().world);
        ++foreign->tick;
        rejects([&]{(void)c::decode(bytes,*foreign);},
                "economy component accepted a foreign world tick");
        auto invalid=std::make_unique<integrated::State>();
        invalid->world=sim->state().world;
        c::install(*invalid,*snapshot);
        invalid->animals.groups[0].count=livestock::capacity+1;
        rejects([&]{(void)c::encode(*invalid);},
                "invalid livestock count crossed the economy boundary");
        std::cout<<"PASS full-engine economy component persistence\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL economy component: "<<e.what()<<'\n';
        return 1;
    }
}
