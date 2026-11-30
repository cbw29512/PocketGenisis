#pragma once
#include "lab_ecology_evidence.hpp"
#include "lab_horizon.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

namespace genesis::lab {
// Scratch-only control. No human tick or lifecycle is executed. The
// generated founder records are inert and are never exported as people.
inline int nature_only(const integrated::State& initial,std::uint64_t requested,
                       std::uint64_t end,const std::string& prefix,
                       std::uint64_t sample_ticks=default_sample_ticks){
    if(initial.world.tick||!horizon_valid(end,true)||!sample_valid(sample_ticks))
        throw std::runtime_error("nature-only horizon must be a positive multiple of 60");
    auto s=std::make_unique<integrated::State>(initial);
    auto& w=s->world;
    regional_weather::Cache climate{w.seed};
    const terrain_renewal::Policy renewal{s->terrain,{s->sites},s->wild,&climate
#ifdef PG_ROOTED_FORAGE_PROBE
            ,&s->wild
#endif
#ifdef PG_DIFFUSE_LAND_WATER_PROBE
        ,&s->drainage
#endif
    };
    EcologyEvidence evidence(prefix);
    const auto sample=[&](){
        if(!wildlife::valid(s->wild)||!freshwater::valid(s->fish)||
           s->initial_wild+s->ecology.births!=wildlife::population(s->wild)+s->ecology.deaths||
           s->ecology.hunted||s->fish.caught||livestock::captures(s->animals))
            throw std::runtime_error("nature-only conservation failed");
        std::uint64_t food=0,water=0;
        for(const auto& tile:w.tiles){food+=tile.food;water+=tile.water;}
        std::cout<<requested<<','<<w.seed<<','<<w.tick<<','
                 <<(w.tick==end?"complete":w.tick?"sample":"start")<<','
                 <<food<<','<<water<<','<<wildlife::population(s->wild)<<','
                 <<freshwater::population(s->fish)<<std::endl;
        if(!std::cout)throw std::runtime_error("nature-only metrics failed");
        evidence.sample(*s);
    };
    std::cout<<"requested_seed,accepted_seed,tick,status,food,water,wildlife,fish\n";
    sample();
    while(w.tick<end){
        w.tick+=60; // only scheduled ecology boundaries; never a human tick
        Production produced{};
        renew_natural_stocks(w,produced,renewal);
#ifdef PG_HABITAT_ECOLOGY_PROBE
        wildlife::advance(w,s->wild,s->ecology,wildlife::predator_candidate,false,
                          wildlife::TerrainHabitat{s->terrain});
#else
        wildlife::advance(w,s->wild,s->ecology,wildlife::predator_candidate,false);
#endif
        freshwater::pulse(w,s->fish,true,&s->drainage);
        if(w.tick%sample_ticks==0||w.tick==end)sample();
    }
    return 0;
}
}
