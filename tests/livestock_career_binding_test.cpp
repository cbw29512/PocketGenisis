#define PG_D1000_RESEARCH_PROBE
#define PG_LAB_CAREER_EVIDENCE
#include "../core/integrated_profile.hpp"
#include "../core/livestock.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace herd=livestock;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Capture {
    livestock_work::Receipt last{};
    unsigned count{};
    static void receive(void* context,const livestock_work::Receipt& r) noexcept {
        auto& c=*static_cast<Capture*>(context);c.last=r;++c.count;
    }
};
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto wild=std::make_unique<wildlife::Wildlife>();
        auto research=std::make_unique<discovery::State>();
        w->tick=20*ticks_per_year;w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;c.parent1=1;c.parent2=2;
        c.x=11;c.y=10;c.personality.fill(50);
        construction::State sites{};herd::State animals{};
        const unsigned pen=10+10*width,source=pen+1;
        sites.sites[construction::enclosure].stage=construction::Stage::complete;
        sites.sites[construction::enclosure].tile=pen;
        herd::mark_development(*w,sites,*wild);
        w->tiles[source].food=40;w->tiles[source].water=40;
        w->tiles[pen].food=10;w->tiles[pen].water=10;
        wild->tiles[source].count[wildlife::cattle]=2;
        auto* held=discovery::insert_holder(*research,c.id);
        check(held!=nullptr,"holder");
        held->community=0;research->community_count=1;research->communities[0].id=7;
        auto& tech=research->communities[0].annual[discovery::husbandry];
        Capture observed{};
        livestock_work::context=&observed;livestock_work::sink=Capture::receive;
        const auto rng=w->streams[genesis::research].state;
        check(herd::work(*w,*research,sites,*wild,animals,c)==herd::Task::none&&!observed.count,
              "no technology means no handler work");
        tech.level=2;tech.historical_max=5;
        for(unsigned i=0;i<2;++i)
            check(herd::work(*w,*research,sites,*wild,animals,c)==herd::Task::capture,"actual capture");
        check(observed.count==2&&animals.groups[0].count==2&&
              observed.last.community==7&&observed.last.level==2&&observed.last.role==6&&
              observed.last.before.wild==observed.last.after.wild+1,"actual role, level and transfer receipt");
        check(herd::work(*w,*research,sites,*wild,animals,c)==herd::Task::supply_food&&
              observed.last.before.source_food-observed.last.after.source_food==
              observed.last.after.pen_food-observed.last.before.pen_food,"paid food supply");
        tech.level=0;
        const auto n=observed.count;
        check(herd::work(*w,*research,sites,*wild,animals,c)==herd::Task::none&&observed.count==n,
              "loss of knowledge blocks further work");
        check(herd::valid(animals)&&w->streams[genesis::research].state==rng,
              "conservation and unchanged research RNG");
        livestock_work::sink=nullptr;livestock_work::context=nullptr;
        std::cout<<"PASS actual livestock role admission, paid transfers and knowledge loss\n";return 0;
    }catch(const std::exception& e){
        livestock_work::sink=nullptr;livestock_work::context=nullptr;
        std::cerr<<"FAIL "<<e.what()<<'\n';return 1;
    }
}
