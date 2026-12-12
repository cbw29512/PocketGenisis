#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../storage/lab_full_archive_checkpoint.hpp"
#include "../storage/lab_full_history_index.hpp"
#include "../tools/lab_full_statistics_population.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static void setup(World& w){
    initialize(w,42);w.tick=20*ticks_per_year;w.descendant_count=2;w.next_citizen_id=5;
    for(unsigned i=0;i<2;++i){
        auto& c=w.descendants[i];c.id=i+3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10+i;c.y=10;c.health=10;c.lifespan_years=70;
    }
}
int main(){
    try{
        auto sim=std::make_unique<integrated::State>();auto& w=sim->world;setup(w);
        auto proof=std::make_unique<hazard_death::WildlifeFatalities>();
        check(!proof->apply(w,0,99,injury::Source::accident,100,false,nullptr)&&w.descendants[0].health==10,
              "uncompiled cause must not mutate wildlife-only profile");
        founder_policy::Sanctuary eden{10,10,1,1};
        check(!proof->apply(w,0,1,100,true,&eden)&&w.descendants[0].health==10,
              "Eden cannot receive hazard damage");
        check(proof->apply(w,0,2,3,false,nullptr)&&w.descendants[0].health==7&&!proof->has(0),
              "nonfatal damage uses common injury arithmetic");
        check(proof->apply(w,0,3,100,false,nullptr)&&proof->matches(w,0),"actual lethal receipt");
        check(!proof->apply(w,0,4,100,false,nullptr),"duplicate lethal ownership");
        check(!update_mortality(w),"unowned zero health rejected");
        ++w.tick;
        check(!update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},false,nullptr,proof.get()),
              "stale fatality rejected");
        --w.tick;
        DiseaseFatalities disease_proof;disease_proof.set(0);
        check(!update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},false,&disease_proof,proof.get()),
              "overlapping cause owners rejected");
        check(update_mortality(w,NoRecoveryBonus{},ExistingOldAge{},false,nullptr,proof.get())&&
              w.archive_count==1&&w.descendant_count==1&&w.descendants[0].id==4&&
              w.archive[0].cause==DeathCause::wildlife,"authoritative archive and compaction");
        namespace hist=storage::lab_full_history;
        hist::Segment segment{storage::lab_full_archive_checkpoint::profile_identity(),w.seed,0,{w.archive[0]}};
        const auto bytes=hist::encode(segment);
        const auto decoded=hist::decode(bytes,segment.profile_identity);
        check(decoded.records[0].citizen.id==3&&decoded.records[0].cause==DeathCause::wildlife&&
              hist::encode(decoded)==bytes,"wildlife archive roundtrip");
        lab::full_engine::YearRow row{};
        lab::full_engine::capture_population(*sim,row);
        check(row.wildlife_deaths==1&&row.deaths==1&&row.disease==0,"independent population counters");
        std::cout<<"PASS wildlife mortality ownership, protection, stale proof, compaction and archive\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
