#define PG_D1000_RESEARCH_PROBE
#define PG_MORTAL_FARMING_PROBE
#define PG_LAB_FARM_WORK_EVIDENCE
#include "../core/integrated_profile.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace role=career::registry;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    farm_work::Receipt last{};
    unsigned count{};
    static void collect(void* context,const farm_work::Receipt& r) noexcept {
        auto& self=*static_cast<Capture*>(context);self.last=r;++self.count;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto knowledge=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;
        w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=10;c.y=10;c.personality.fill(50);
        construction::State sites{};auto& plot=sites.sites[construction::field];
        plot.stage=construction::Stage::complete;plot.tile=construction::location(c);
        agriculture::State crop{};crop.stage=4;crop.last_work=1;
        auto& tile=w->tiles[plot.tile];tile.food=10;tile.water=40;
        auto* h=discovery::insert_holder(*knowledge,3);
        check(h!=nullptr,"holder");
        knowledge->community_count=1;knowledge->communities[0].id=7;
        h->community=0;
        Capture evidence{};
        farm_work::context=&evidence;farm_work::sink=Capture::collect;
        const auto rng=w->streams[research].state;
        check(agriculture::work(*w,*knowledge,sites,crop,c)==agriculture::Task::none&&
              !evidence.count&&tile.food==10,"no knowledge: no job or output");
        auto& tech=knowledge->communities[0].annual[discovery::farming];
        tech.level=2;tech.historical_max=5;
        const auto yield=agriculture::expected_yield(crop);
        check(agriculture::work(*w,*knowledge,sites,crop,c)==agriculture::Task::harvest&&
              evidence.count==1&&tile.food==10+yield&&crop.mortal_tasks==1,
              "actual qualified farm work");
        const auto& r=evidence.last;
        check(r.role_id==unsigned(role::Role::farmer)&&r.community==7&&r.retained_level==2&&
              r.actor_knows&&r.food_after-r.food_before==yield&&r.water_before==r.water_after,
              "actual technology, occupation and output receipt");
        crop.stage=4;crop.last_work=1;tile.food=10;tech.level=0;
        check(agriculture::work(*w,*knowledge,sites,crop,c)==agriculture::Task::none&&evidence.count==1,
              "knowledge loss stops new untrained work");
        c.farming_lessons=7;
        check(agriculture::work(*w,*knowledge,sites,crop,c)==agriculture::Task::harvest&&
              evidence.count==2&&!evidence.last.actor_knows&&evidence.last.lesson_mask==7&&
              !evidence.last.retained_level,"earned qualification remains distinct from lost community level");
        check(w->streams[research].state==rng,"no additional research randomness");
        check(agriculture::role_for_task(agriculture::Task::distribute)==role::Role::farm_logistics,
              "transport is not crop production");
        farm_work::sink=nullptr;farm_work::context=nullptr;
        std::cout<<"PASS actual farm career admission, technology attribution, loss and retained skill\n";
        return 0;
    }catch(const std::exception& e){
        farm_work::sink=nullptr;farm_work::context=nullptr;
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;
    }
}
