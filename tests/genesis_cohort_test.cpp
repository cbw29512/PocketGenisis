#include "../tools/lab_full_statistics.hpp"
#include "../core/genesis_cohort.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace g=genesis_cohort;
static void check(bool condition,const char* message){
    if(!condition)throw std::runtime_error(message);
}
int main(){
    try{
        auto world=std::make_unique<World>();
        initialize(*world,42);
        auto& w=*world;
        founder_policy::Sanctuary eden{0,0,1,1,founder_policy::Phase::founding};
        for(auto& f:w.founders){f.x=0;f.y=0;}
        const auto streams=w.streams;
        const auto initial=g::propose(w,eden),repeat=g::propose(w,eden);
        check(initial.status==g::Status::ready&&initial.reason==g::Reason::initial_genesis&&
              initial.generation_id==3&&initial.creation_tick==0,"initial creation proposal");
        for(unsigned i=0;i<g::size;++i){
            const auto& a=initial.arrivals[i];const auto& c=a.citizen;
            check(c.id==i+3&&c.parent1==1&&c.parent2==2&&a.generation_id==3&&
                  a.initial_age_years==18&&a.creation_tick==0&&
                  a.origin==g::Origin::founder_creation,"permanent genealogy and explicit origin");
            check(c.health==100&&!c.hunger&&!c.thirst&&c.purpose==Purpose::none&&
                  land_walkable(w,c.x,c.y)&&!founder_policy::contains(eden,c.x,c.y),
                  "initial needs and legal departure placement");
            check(c.personality==repeat.arrivals[i].citizen.personality&&
                  c.x==repeat.arrivals[i].citizen.x&&c.y==repeat.arrivals[i].citizen.y,
                  "same seed reproducibility");
        }
        check(initial.arrivals[0].citizen.personality!=initial.arrivals[1].citizen.personality,
              "fixture has individual variation");
        check(!w.descendant_count&&w.next_citizen_id==3&&!w.archive_count,
              "proposal must never mutate world identities");
        for(unsigned i=0;i<streams.size();++i)
            check(streams[i].state==w.streams[i].state,"shared RNG changed");
        // Any survivor prevents intervention, irrespective of fertility.
        w.tick=100*ticks_per_year;
        w.next_citizen_id=23;
        for(unsigned count=1;count<20;++count){
            w.descendant_count=count;
            for(unsigned i=0;i<count;++i){
                w.descendants[i]=Citizen{};
                w.descendants[i].id=i+3;
                w.descendants[i].birth_tick=1; // elder, no reproductive future
            }
            check(g::propose(w,eden).status==g::Status::mortal_survives,
                  "nonzero population triggered a new generation");
        }
        w.descendant_count=0;w.archive_count=20;
        const auto recovery=g::propose(w,eden);
        check(recovery.status==g::Status::ready&&
              recovery.reason==g::Reason::extinction_recovery&&
              recovery.generation_id==23&&recovery.creation_tick==w.tick,
              "extinction starts a new branch at current time");
        check(recovery.arrivals[0].citizen.id==23&&recovery.arrivals[19].citizen.id==42&&
              recovery.arrivals[0].citizen.parent1==1&&recovery.arrivals[0].citizen.parent2==2,
              "new branch preserves both founder roots");
        check(w.archive_count==20&&w.next_citizen_id==23,"history changed during proposal");
        w.pregnancy_count=1;
        check(g::propose(w,eden).status==g::Status::pending_gestation,"unresolved gestation");
        w.pregnancy_count=0;w.archive_count=history_capacity-19;
        check(g::propose(w,eden).status==g::Status::capacity,"partial cohort capacity admitted");
        w.archive_count=20;w.next_citizen_id=UINT64_MAX-19;
        check(g::propose(w,eden).status==g::Status::capacity,"identity exhaustion admitted");
        std::cout<<"PASS deterministic twenty-adult proposal and extinction-only admission\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Genesis cohort: "<<e.what()<<'\n';return 1;
    }
}
