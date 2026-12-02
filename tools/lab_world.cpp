#define PG_LAB_DISEASE_EVIDENCE
#include "../core/integrated_world.hpp"
#include "lab_evidence.hpp"
#include "lab_longevity_rules.hpp"
#include "lab_nature_control.hpp"
#include "lab_horizon.hpp"
#include "../core/admission_headroom.hpp"
#include <algorithm>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;

static std::uint64_t number(const char* value) {
    const std::string s(value);
    if(s.empty()||s.find_first_not_of("0123456789")!=std::string::npos)
        throw std::runtime_error("expected unsigned integer");
    return std::stoull(s);
}
static void row(const integrated::State& s,std::uint64_t requested,std::size_t peak,const char* status) {
    const auto& w=s.world;
#ifdef PG_PORTABLE_SUPPLIES_PROBE
    if(!portable::valid_ledger(w))throw std::runtime_error("portable supply conservation failed");
#endif
    const auto headroom=admission_headroom(w);
    std::array<std::uint64_t,7> causes{};
    std::array<std::uint64_t,5> stages{};
    std::uint64_t infant_deaths=0,food=0,water=0;
    for(std::size_t i=0;i<w.archive_count;++i){
        const auto& d=w.archive[i];
        ++causes.at(unsigned(d.cause));
        if(d.death_tick-d.citizen.birth_tick<2*ticks_per_year)++infant_deaths;
    }
    for(std::size_t i=0;i<w.descendant_count;++i)
        ++stages.at(unsigned(life_stage(w.descendants[i],w.tick)));
    for(const auto& t:w.tiles){food+=t.food;water+=t.water;}
    std::cout<<requested<<','<<w.seed<<','<<w.tick<<','<<status<<','
             <<w.descendant_count+2<<','<<peak<<','<<w.next_citizen_id-3<<','
             <<w.archive_count<<','<<w.pregnancy_count<<','<<infant_deaths;
    for(unsigned i=1;i<causes.size();++i)std::cout<<','<<causes[i];
    for(auto n:stages)std::cout<<','<<n;
    std::cout<<','<<headroom.active_remaining<<','<<headroom.history_remaining
             <<','<<food<<','<<water<<','<<wildlife::population(s.wild)
             <<','<<freshwater::population(s.fish)<<','<<discovery::discovered(s.knowledge)
             <<','<<s.knowledge.attempts<<','<<unsigned(w.founders[0].health)
             <<','<<unsigned(w.founders[1].health)<<std::endl;
    if(!std::cout)throw std::runtime_error("metric output failed");
}
int main(int argc,char** argv){
    try{
        if(argc!=4&&argc!=6&&argc!=7&&argc!=8)throw std::runtime_error("usage: lab-world SEED TICKS RESEARCH_CADENCE [SITE EVIDENCE_PREFIX [nature-only [SAMPLE_TICKS]]]");
        if(argc>=7&&std::string(argv[6])!="nature-only")throw std::runtime_error("unknown control mode");
        const auto seed=number(argv[1]),end=number(argv[2]),cadence=number(argv[3]);
        const bool nature=argc>=7;
        const auto sample_ticks=argc==8?number(argv[7]):lab::default_sample_ticks;
        if(!lab::horizon_valid(end,nature)||!cadence||!lab::sample_valid(sample_ticks))
            throw std::runtime_error("invalid tick or cadence limit");
        auto sim=std::make_unique<integrated::Simulation>();
        if(!sim->create(seed))throw std::runtime_error("founding rejected");
        std::unique_ptr<lab::Evidence> evidence;
        if(argc>=6){
            if(!lab::start_in(sim,argv[4])){
                std::cerr<<"LAB site unavailable: "<<argv[4]<<'\n';return 4;
            }
            if(nature)return lab::nature_only(sim->state(),seed,end,argv[5],sample_ticks);
            lab::write_longevity_rules(argv[5]);
            evidence=std::make_unique<lab::Evidence>(argv[5],sim->state(),argv[4]);
        }
        std::cerr<<"LAB profile active="<<descendant_capacity+2
                 <<" history="<<history_capacity<<" map="<<width<<'x'<<height
                 <<" cadence="<<cadence<<'\n';
        std::cout<<"requested_seed,accepted_seed,tick,status,living,peak,births,deaths,pregnancies,under2_deaths,"
                 <<"starvation,dehydration,old_age,childbirth,disease,parental_childbirth,"
                 <<"infants,children,adolescents,adults,elders,active_remaining,history_remaining,"
                 <<"food,water,wildlife,fish,discoveries,research_attempts,founder1_health,founder2_health\n";
        std::size_t peak=2;
        row(sim->state(),seed,peak,"start");
        while(sim->state().world.tick<end){
            if(!world_step::step(*sim,cadence))throw std::runtime_error("step failed at "+std::to_string(sim->state().world.tick));
            const auto& s=sim->state();
            if(evidence)evidence->step(*sim);
            peak=std::max(peak,s.world.descendant_count+2);
            const auto h=admission_headroom(s.world);
            if(!h.valid)throw std::runtime_error("invalid capacity accounting");
            // Stop at software limits, not as a biological outcome.
            const bool capped=!h.active_remaining||!h.history_remaining;
            const bool finished=s.world.tick==end;
            if(capped||finished||s.world.tick%3600==0){
                if(!integrated::valid(s))throw std::runtime_error("boundary invariant failed");
                row(s,seed,peak,capped?"capacity_stop":finished?"complete":"sample");
                if(evidence)evidence->snapshot(s);
            }
            if(capped)return 3;
        }
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"LAB FAILED "<<e.what()<<'\n';return 1;
    }
}
