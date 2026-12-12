// Controlled actual delivery and full-engine CSV writer, no year-scale simulation.
#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#define PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#include "../../tools/lab_full_profile.hpp"
#include "../../tools/lab_evidence.hpp"
#include <iostream>
using namespace genesis;
static void safe_roll(Rng& stream){
    // Same controlled healthy-delivery selection as the existing parenthood writer test.
    for(std::uint64_t seed=1;seed<10000;++seed){
        Rng trial{seed};std::uint32_t roll{};
        if(trial.bounded(10000,roll)&&roll>=1500){stream.state=seed;return;}
    }
    throw std::runtime_error("no healthy fixture roll");
}
int main(int argc,char** argv){
    if(argc!=2)return 1;
    try{
        auto sim=std::make_unique<integrated::Simulation>();
        if(!sim->create(42))return 2;
        auto& s=const_cast<integrated::State&>(sim->state());auto& w=s.world;
        w.tick=1;deliver(w,w.founders[0],w.founders[1],true);
        w.tick=2;deliver(w,w.founders[0],w.founders[1],true);
        w.tick=25*ticks_per_year;
        if(w.descendant_count!=2)return 3;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c.purpose=Purpose::gatherer;
            c.health=100;c.hunger=c.thirst=0;
        }
        lab::Evidence evidence(argv[1],s,"natural");
        safe_roll(w.streams[health_events]);safe_roll(w.streams[parental_health_events]);
        ++w.tick;deliver(w,w.descendants[0],w.descendants[1]);
        if(w.descendant_count!=3||w.descendants[2].id!=5)return 4;
        evidence.step(*sim);
        evidence.snapshot(s);
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 5;}
}
