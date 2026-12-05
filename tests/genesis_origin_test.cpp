#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#include "../tools/lab_full_statistics.hpp"
#include "../core/genesis_cohort.hpp"
#include "../storage/lab_world_component.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace g=genesis_cohort;
namespace b=storage::lab_biology;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
int main(){
    try{
        static_assert(b::version==4);
        auto world=std::make_unique<World>();auto& w=*world;
        initialize(w,42);
        founder_policy::Sanctuary eden{0,0,1,1,founder_policy::Phase::founding};
        for(auto& f:w.founders){f.x=0;f.y=0;}
        const auto cohort=g::propose(w,eden);
        check(cohort.status==g::Status::ready,"origin fixture proposal");
        // Isolated codec fixture ONLY: not an authoritative creation transaction.
        for(const auto& arrival:cohort.arrivals)
            w.descendants[w.descendant_count++]=arrival.citizen;
        w.next_citizen_id+=g::size;
        for(unsigned i=0;i<g::size;++i){
            const auto& c=w.descendants[i];
            check(founder_created(c)&&valid_origin(c)&&valid_arrival(c,0)&&
                biological_age_years(c,0)==18&&life_stage(c,0)==LifeStage::adult,
                "created adult origin and age");
            check(biological_age_years(c,37*ticks_per_year)==55&&
                life_stage(c,37*ticks_per_year)==LifeStage::elder,"age offset through elder boundary");
        }
        check(valid_population(w),"created adults rejected by population validation");
        const auto bytes=b::encode(w);
        auto restored=b::decode(bytes,w.seed,w.tick);
        check(b::encode(*restored)==bytes&&restored->descendants[0].genesis_generation_id==3&&
              restored->descendants[0].initial_age_years==18,"origin schema roundtrip");
        Citizen child{};child.id=23;child.parent1=3;child.parent2=4;child.birth_tick=gestation_ticks;
        const auto lookup=[&](std::uint64_t id){return PersonRecord{live_citizen(w,id),false,0};};
        check(valid_genealogy(child,child.birth_tick,24,lookup),"created adults cannot be biological parents");
        check(!founder_created(child)&&biological_age_years(child,child.birth_tick)==0,
              "ordinary child incorrectly receives creation age");
        auto invalid=w.descendants[0];invalid.initial_age_years=17;
        check(!valid_origin(invalid),"invalid creation age accepted");
        invalid=w.descendants[0];invalid.parent1=3;
        check(!valid_origin(invalid),"incorrect founder genealogy accepted");
        invalid=w.descendants[0];invalid.genesis_generation_id=0;
        check(!valid_origin(invalid)&&!valid_arrival(invalid,0),"fake biological tick-zero birth accepted");
        std::cout<<"PASS created origin, biological age, genealogy and codec roundtrip\n";return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Genesis origin: "<<e.what()<<'\n';return 1;
    }
}
