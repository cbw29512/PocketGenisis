#define PG_AGRICULTURE_PROBE
#include "../core/knowledge_continuity.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace k=genesis::knowledge_continuity;
namespace d=genesis::discovery;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        w->descendant_count=1;w->descendants[0].id=3;
        auto& gardener=w->descendants[0];auto& founder=w->founders[0];
        gardener.x=founder.x=5;gardener.y=founder.y=6;
        gardener.health=founder.health=100;
        gardener.hunger=founder.hunger=gardener.thirst=founder.thirst=0;
        gardener.action=founder.action=Action::idle;
        const auto pre=d::rules[d::farming].prerequisites;
        k::Holder rows[]={{1,pre},{2,0},{3,static_cast<d::Mask>(pre|d::tech_bit(d::farming))}};
        std::size_t count=0;
        check(k::living_count(*w,rows,3,d::farming,count)&&count==1,"one mortal gardener");
        w->descendant_count=0;w->archive_count=1;w->archive[0].citizen=gardener;
        check(k::living_count(*w,rows,3,d::farming,count)&&count==0,"archived gardener not living knowledge");
        w->descendant_count=1;w->archive_count=0;
        founder.x=6;
        check(k::teach(gardener,rows[2],founder,rows[0],d::farming)==k::Result::invalid,"neighbor is not co-location");
        founder.x=5;gardener.health=0;
        check(k::teach(gardener,rows[2],founder,rows[0],d::farming)==k::Result::invalid,"incapacitated teacher");
        gardener.health=100;
        check(k::teach(gardener,rows[2],founder,rows[0],d::farming)==k::Result::learned,"actual local teaching");
        w->descendant_count=0;
        check(k::living_count(*w,rows,3,d::farming,count)&&count==1,"founder retains personal knowledge after collapse");
        // Independent scenario: a founder never learned farming and examines actual evidence.
        k::Holder learner{1,pre};
        k::Evidence evidence{7,static_cast<std::uint16_t>(6*width+5),d::farming,100};
        check(k::study(founder,learner,evidence,false,0)==k::Result::invalid,"work required");
        auto damaged=evidence;damaged.condition=0;
        check(k::study(founder,learner,damaged,true,0)==k::Result::invalid,"destroyed artifact");
        auto remote=evidence;++remote.tile;
        check(k::study(founder,learner,remote,true,0)==k::Result::invalid,"remote artifact");
        k::Holder unprepared{1,0};
        check(k::study(founder,unprepared,evidence,true,0)==k::Result::invalid,"prerequisites");
        check(k::study(founder,learner,evidence,true,100)==k::Result::failed&&!k::holds(learner,d::farming),"99 percent failure boundary");
        check(k::study(founder,learner,evidence,true,99)==k::Result::learned&&k::holds(learner,d::farming),"one percent success boundary");
        check(k::study(founder,learner,evidence,true,0)==k::Result::invalid,"no duplicate learning");
        rows[1].citizen_id=1;
        check(!k::living_count(*w,rows,3,d::farming,count),"duplicate holders rejected");
        std::cout<<"PASS personal knowledge loss, founder retention, local teaching and rare study\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
