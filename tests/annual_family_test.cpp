#define PG_DISPOSABLE_SCALE_PROBE
#define PG_AGE_FERTILITY_LAB_PROBE
#define PG_ANNUAL_FAMILY_PROBE
#include "../core/lifecycle.hpp"
#include "../core/founder_policy.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace a=annual_family;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        for(std::uint64_t id=3;id<150;++id){
            unsigned n=0;
            for(std::uint64_t tick=ticks_per_year+600;tick<=2*ticks_per_year;tick+=600)
                {
                    const auto scheduled=a::due(42,id,tick);
                    check(scheduled==(id%a::slots==a::due_residue(42,tick)),
                          "precomputed residue matches original schedule");
                    n+=scheduled;
                }
            check(n==1,"one annual date per mortal");
        }
        check(!a::due(42,1,600)&&!a::due(42,2,600),"Watchers excluded");
        auto world=std::make_unique<World>();initialize(*world,42);
        auto& w=*world;
        constexpr std::uint64_t year=31;
        const auto start=(year-1)*ticks_per_year;
        w.descendant_count=74;w.next_citizen_id=77;
        for(std::size_t i=0;i<w.descendant_count;++i){
            auto& c=w.descendants[i];c=Citizen{};c.id=i+3;c.parent1=1;c.parent2=2;
            c.birth_tick=start-ticks_per_year;c.x=0;c.y=0;
        }
        for(unsigned i:{0u,1u,72u,73u}){
            auto& c=w.descendants[i];c.birth_tick=start-25*ticks_per_year;
            c.x=i<2?10:30;c.y=10;c.health=100;
        }
        bool found=false;
        for(std::uint64_t seed=0;seed<10000;++seed){
            w.seed=seed;w.tick=start+a::slot(seed,3,year)*600;
            if(a::roll(seed,3,year)<a::chance(w.descendants[0],w.descendants[1],w.tick)&&
               a::roll(seed,75,year)<a::chance(w.descendants[72],w.descendants[73],w.tick)){
                found=true;break;
            }
        }
        check(found,"two independently successful initiators");
        const auto rng=w.streams[reproduction].state;
        attempt_conception(w);
        check(w.pregnancy_count==2&&valid_gestations(w),"two independent families in same pulse");
        check(w.pregnancies[0].parent1==3&&w.pregnancies[0].parent2==4&&
              w.pregnancies[1].parent1==75&&w.pregnancies[1].parent2==76,"local actual parents");
        check(w.streams[reproduction].state==rng,"no shared RNG change");
        attempt_conception(w);check(w.pregnancy_count==2,"busy parents prevent overlap");
        w.pregnancies={};w.pregnancy_count=0;
        w.descendants[1].health=1;w.descendants[73].x=50;
        attempt_conception(w);check(!w.pregnancy_count,"unhealthy or distant partners excluded");
        auto young=w.descendants[0],old=w.descendants[0];
        // A separate legal chronological fixture: age 50 cannot exist at
        // world year 31. The old test underflowed the unsigned birth tick.
        const auto age_tick=60*ticks_per_year+1;
        young.birth_tick=age_tick-25*ticks_per_year;
        old.birth_tick=age_tick-50*ticks_per_year;
        check(a::chance(young,young,age_tick)==250&&a::chance(young,old,age_tick)==3,
              "exact age-adjusted d1000 threshold");
        old.birth_tick=age_tick-55*ticks_per_year;
        check(!a::chance(young,old,age_tick),"no conception at excluded age");
        // Real founding bridge: no injected mortal or artificial birth.
        initialize(w,42);
        w.founders[0].x=10;w.founders[0].y=10;
        w.founders[1].x=11;w.founders[1].y=10;
        for(std::uint64_t tick=600;tick<=ticks_per_year&&!w.pregnancy_count;tick+=600){
            w.tick=tick;
            attempt_conception(w);
        }
        check(w.pregnancy_count==1&&w.pregnancies[0].parent1==1&&
              w.pregnancies[0].parent2==2,"founding can begin");
        // A successful founder pregnancy follows the normal delivery path.
        w.tick=w.pregnancies[0].due_tick;
        update_lifecycle(w);
        check(w.next_citizen_id==4&&w.descendant_count+w.archive_count==1&&
              valid_population(w),"founding delivery preserves genealogy and history");
        initialize(w,42);w.tick=600;
        w.founders[0].x=10;w.founders[0].y=10;
        w.founders[1].x=11;w.founders[1].y=10;
        const auto before=w.streams[reproduction].state;
        attempt_conception(w,founder_policy::MortalParentAdmission{});
        check(!w.pregnancy_count&&w.streams[reproduction].state==before,
              "explicit Garden admission still owns Watcher gestation");
        // Founders stop once two mortals can reach reproductive adulthood.
        w.descendant_count=2;w.next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w.descendants[i];c=Citizen{};c.id=i+3;
            c.parent1=1;c.parent2=2;c.birth_tick=1;
        }
        for(w.tick=600;w.tick<=ticks_per_year;w.tick+=600)attempt_conception(w);
        check(!w.pregnancy_count&&w.streams[reproduction].state==before,
              "no founder population supplementation");
        std::cout<<"PASS annual mortal conception, independent families and local admission\n";return 0;
    }catch(const std::exception& ex){std::cerr<<"FAIL "<<ex.what()<<'\n';return 1;}
}
