#define PG_MORTAL_FARMING_PROBE
#define PG_LAB_FARM_WORK_EVIDENCE
#include "../core/integrated_profile.hpp"
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        struct Capture { unsigned count{}; farm_work::Receipt first{},last{}; } capture;
        farm_work::context=&capture;
        farm_work::sink=[](void* ctx,const farm_work::Receipt& r) noexcept {
            auto& out=*static_cast<Capture*>(ctx);
            if(!out.count)out.first=r;
            out.last=r;++out.count;
        };
        World w{};initialize(w,42);
        w.tick=20*ticks_per_year;
        auto& teacher=w.founders[0];teacher.x=10;teacher.y=10;
        w.descendant_count=3;w.next_citizen_id=6;
        for(unsigned i=0;i<3;++i){
            auto& c=w.descendants[i];c.id=3+i;c.birth_tick=1;c.parent1=1;c.parent2=2;
            c.x=10;c.y=10;
        }
        auto& pupil=w.descendants[0];auto& distant=w.descendants[1];
        distant.x=20;w.descendants[2].birth_tick=w.tick-100;
        discovery::State knowledge{};knowledge.known[0]=discovery::tech_bit(discovery::farming);
        construction::State sites{};
        auto& plot=sites.sites[construction::field];
        plot.stage=construction::Stage::complete;plot.tile=construction::location(teacher);
        auto& tile=w.tiles[plot.tile];tile.food=50;tile.water=80;
        agriculture::State crop{};
        using agriculture::Task;
        check(agriculture::work(w,knowledge,sites,crop,pupil)==Task::none,"untrained cannot farm");
        check(agriculture::work(w,knowledge,sites,crop,teacher)==Task::plant,"actual planting");
        check(pupil.farming_lessons==1&&tile.food==48&&tile.water==79,"local plant lesson and debit");
        check(capture.count==1&&capture.first.actor_id==teacher.id&&capture.first.learner_id==pupil.id&&
              capture.first.food_before==50&&capture.first.food_after==48&&capture.first.water_before==80&&
              capture.first.water_after==79&&capture.first.stage_before==0&&capture.first.stage_after==1,
              "actual plant and local learner receipt");
        for(unsigned i=0;i<3;++i){
            w.tick+=agriculture::work_interval;
            check(agriculture::work(w,knowledge,sites,crop,teacher)==Task::tend,"actual tending");
        }
        w.tick+=agriculture::work_interval;
        check(agriculture::work(w,knowledge,sites,crop,teacher)==Task::harvest,"actual harvest");
        check(pupil.farming_lessons==7&&crop.observed_lessons==3,"three distinct lessons");
        check(distant.farming_lessons==0&&w.descendants[2].farming_lessons==0,"no distant or child lesson");
        check(!teacher.farming_lessons,"founder unchanged");
        check(agriculture::trained_mortal(w,pupil),"adult qualifies");
        const auto food=tile.food,water=tile.water;
        pupil.hunger=12;
        check(agriculture::work(w,knowledge,sites,crop,pupil)==Task::none,"urgent needs block labor");
        pupil.hunger=0;pupil.x=11;
        check(agriculture::work(w,knowledge,sites,crop,pupil)==Task::none,"no remote work");
        pupil.x=10;++w.tick;
        check(agriculture::work(w,knowledge,sites,crop,pupil)==Task::plant,"trained mortal performs actual work");
        check(tile.food==food-agriculture::seed_cost&&tile.water==water-1,"conserved inputs");
        check(crop.mortal_tasks==1&&agriculture::valid(crop),"operation counters reconcile");
        check(capture.count==6&&capture.last.actor_id==pupil.id&&capture.last.learner_id==0,
              "only successful work recorded, mortal task attributed");
        farm_work::sink=nullptr;farm_work::context=nullptr;
        pupil.farming_lessons=8;check(!valid_agent(pupil),"invalid lessons rejected");
        std::cout<<"PASS local learning, mortal crop work, eligibility and conservation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
