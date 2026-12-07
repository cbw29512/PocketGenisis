#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_SHARED_HAZARD_EXPERIMENT
#define PG_LAB_CAREER_TIME_EXPERIMENT
#define PG_LAB_WORK_ACCIDENT_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../core/integrated_world.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Evidence {
    unsigned count{};work_accident::Receipt row{};
    static bool collect(void* self,const work_accident::Receipt& r) noexcept {
        auto& e=*static_cast<Evidence*>(self);++e.count;e.row=r;return true;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto knowledge=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;w->descendant_count=2;w->next_citizen_id=5;
        for(unsigned i=0;i<2;++i){
            auto& c=w->descendants[i];c.id=3+i;c.birth_tick=1;c.parent1=1;c.parent2=2;
            c.x=10+i;c.y=10;c.personality.fill(50);c.health=i?83:50;
        }
        auto& c=w->descendants[0];
        construction::State sites{};storage::State reserve{};
        const auto tile=construction::location(c);
        sites.sites[construction::store].stage=construction::Stage::complete;
        sites.sites[construction::store].tile=tile;
        w->tiles[tile].food=50;reserve.target=10;reserve.refilling=true;
        auto* holder=discovery::insert_holder(*knowledge,c.id);
        check(holder!=nullptr,"holder");holder->community=0;
        knowledge->community_count=1;knowledge->communities[0].id=7;
        auto& tech=knowledge->communities[0].annual[discovery::food_storage];
        Evidence observed{};work_accident::sink=Evidence::collect;work_accident::context=&observed;
        bool fatality=false;
        {
            work_accident::Capture capture;
            check(!storage::deposit(*w,sites,reserve,c,knowledge.get()),"unqualified work rejected");
            check(work_accident::finish(*w,capture.pending(),nullptr,fatality)&&!observed.count,
                  "blocked work produces no exposure");
        }
        tech.level=1;
        // Find a deterministic actual failure, never force the live draw.
        bool found=false;
        for(unsigned seed=1;seed<100000;++seed){
            w->seed=seed;
            if(work_accident::propose(*w,c,{w->tick,c.id,7,c.x,c.y}).after==0){found=true;break;}
        }
        check(found,"actual fatal fixture seed");
        w->pregnancy_count=1;w->pregnancies[0]={3,4,w->tick+gestation_ticks};
        {
            work_accident::Capture capture;
            check(storage::deposit(*w,sites,reserve,c,knowledge.get())&&
                  w->tiles[tile].food==49&&c.career_time.ticks[3]==1,"paid deposit");
            check(!storage::deposit(*w,sites,reserve,c,knowledge.get()),"duplicate paid work rejected");
            check(work_accident::finish(*w,capture.pending(),nullptr,fatality)&&fatality,
                  "actual work accident commits through shared mortality");
        }
        check(observed.row.event==work_accident::event_id(w->tick),"actual work event identity");
#ifdef PG_LAB_COMBINED_HAZARD_EXPERIMENT
        check(observed.row.event>(w->tick+1)*descendant_capacity&&
              (observed.row.event&(UINT64_C(1)<<63)),"work and wilderness event namespaces disjoint");
#else
        check(observed.row.event==w->tick*descendant_capacity+1,"isolated event identity preserved");
#endif
        check(observed.count==1&&observed.row.work.role==7&&observed.row.roll==0&&
              observed.row.damage==50,"one real exposure");
        check(w->archive_count==1&&w->archive[0].cause==DeathCause::accident&&
              w->archive[0].citizen.career_time.ticks[3]==1&&
              w->descendant_count==1&&w->descendants[0].id==4&&w->descendants[0].health==83,
              "preserve paid work and no second healing or aging");
        check(!w->pregnancy_count&&w->lost_gestations==1&&w->tiles[tile].food==49,
              "lost gestation and completed resources reconcile");
        work_accident::sink=nullptr;work_accident::context=nullptr;
        std::cout<<"PASS actual work accident, shared archive and lifecycle conservation\n";return 0;
    }catch(const std::exception& e){work_accident::sink=nullptr;work_accident::context=nullptr;
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
