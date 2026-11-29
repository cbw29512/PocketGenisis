#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_PARENTAL_DEVELOPMENT_PROBE
#define PG_RPG_AGING_PROBE
#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_SKILLS_PROBE
#include "../core/ecology.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();initialize(*w,42);
        auto& a=w->founders[0];auto& b=w->founders[1];
        const auto id=skills::Id::gathering;
        check(skills::experience(a.skills,id)==0&&skills::valid(a.skills),"untrained founder");
        check(!skills::award(a.skills,skills::Id::scuba,100),"unavailable technology");
        a.strength=100;a.intelligence=50;
        a.x=b.x=50;a.y=b.y=30;w->tick=100;
        auto& t=w->tiles[30*width+50];t.food=30;t.water=0;
        check(portable::gather(*w,a)&&t.food==29&&skills::experience(a.skills,id)==100,"real practice");
        check(!portable::gather(*w,a)&&skills::experience(a.skills,id)==100,"no duplicate XP");
        skills::find(a.skills,id)->remainder=1;
        check(!skills::valid(a.skills),"untrained skill cannot bank a bonus");
        skills::find(a.skills,id)->remainder=0;
        check(skills::award(a.skills,id,60000)&&skills::level(skills::experience(a.skills,id))==5,"master cap");
        auto* entry=skills::find(a.skills,id);entry->remainder=15;
        a.action=Action::idle;
        check(portable::gather(*w,a)&&a.carried.food==3&&t.food==27,"earned extra paid portion");
        check(portable::valid_ledger(*w),"real stock conservation");
        a.action=Action::idle;
        check(!portable::gather(*w,a)&&t.food==27,"capacity not bypassed");
        b.intelligence=50;b.action=Action::idle;
        check(skills::lesson(a,b,id,w->tick)&&skills::experience(b.skills,id)==100,"local reserved lesson");
        check(a.action==Action::teach_skill&&b.action==Action::learn_skill,"both actions spent");
        check(!skills::lesson(a,b,id,w->tick),"no repeated teaching");
        a.action=b.action=Action::idle;
        b.x=53;check(!skills::lesson(a,b,id,w->tick),"distance gate");
        b.x=50;check(skills::award(b.skills,id,24900),"journeyman");
        check(!skills::lesson(a,b,id,w->tick),"independent mastery required");
        deliver(*w,a,b);
        const auto& child=w->descendant_count?w->descendants[0]:w->archive[0].citizen;
        check(skills::experience(child.skills,id)==0,"skills never inherited");
        entry->remainder=20;check(!valid_agent(a),"invalid skill record");
        std::cout<<"PASS real skill practice, bounded yield, learning and reserved lesson\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
