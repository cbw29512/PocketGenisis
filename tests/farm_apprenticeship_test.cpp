#define PG_MORTAL_FARMING_PROBE
#define PG_FARM_APPRENTICE_PROBE
#include "../core/integrated_profile.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->tick=20*ticks_per_year;
        auto& teacher=w->founders[0];teacher.x=10;teacher.y=10;
        w->descendant_count=1;w->next_citizen_id=4;
        auto& pupil=w->descendants[0];
        pupil.id=3;pupil.birth_tick=1;pupil.parent1=1;pupil.parent2=2;
        pupil.x=13;pupil.y=10;
        discovery::State knowledge{};knowledge.known[0]=discovery::tech_bit(discovery::farming);
        construction::State sites{};storage::State reserve{};settlement::State home{};
        multi_field::State farms{};
        auto& plot=sites.sites[construction::field];
        plot.stage=construction::Stage::complete;plot.tile=construction::location(teacher);
        auto& tile=w->tiles[plot.tile];tile.food=50;tile.water=80;
        auto& crop=farms.crops[0];
        auto seek=[&](){
            multi_field::Work policy{knowledge,sites,reserve,farms,home,60};
            return policy.locality(*w,pupil);
        };
        pupil.thirst=12;check(!seek()&&pupil.x==13,"survival before learning");
        pupil.thirst=0;pupil.x=14;check(!seek(),"no distant field knowledge");
        pupil.x=13;teacher.x=20;check(!seek(),"actual nearby teacher required");
        teacher.x=10;
        check(seek()&&pupil.x==12&&pupil.action==Action::move,"one real approach step");
        pupil.action=Action::idle;check(seek()&&pupil.x==11,"second real step");
        pupil.action=Action::idle;check(seek()&&pupil.action==Action::idle,"wait to observe");
        check(!pupil.farming_lessons&&!crop.observed_lessons,"waiting is not a lesson");
        check(agriculture::work(*w,knowledge,sites,crop,teacher)==agriculture::Task::plant,
              "actual paid planting");
        check(pupil.farming_lessons==1&&crop.observed_lessons==1,"one observed lesson");
        for(unsigned i=0;i<3;++i){
            w->tick+=agriculture::work_interval;
            check(agriculture::work(*w,knowledge,sites,crop,teacher)==agriculture::Task::tend,
                  "actual tending");
        }
        w->tick+=agriculture::work_interval;
        check(agriculture::work(*w,knowledge,sites,crop,teacher)==agriculture::Task::harvest,
              "actual harvest");
        check(pupil.farming_lessons==7&&!seek(),"trained adult no longer seeks apprenticeship");
        pupil.x=10;
        check(agriculture::work(*w,knowledge,sites,crop,pupil)==agriculture::Task::plant&&
              crop.mortal_tasks==1&&agriculture::valid(crop),"mortal performs real work");
        std::cout<<"PASS: active local apprenticeship, survival priority, and actual paid crop work\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
