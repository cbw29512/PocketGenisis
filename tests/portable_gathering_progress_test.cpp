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
#define PG_PORTABLE_USE_FIRST_PROBE
#define PG_SKILLS_PROBE
#define PG_D1000_RESEARCH_PROBE
#include "../core/portable_supplies.hpp"
#include <memory>
#include <iostream>
#include <stdexcept>

using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}

int main(){
    try{
        auto w=std::make_unique<World>();
        initialize(*w,42);
        w->tick=20*ticks_per_year;
        w->descendant_count=1;w->next_citizen_id=4;
        auto& c=w->descendants[0];c.id=3;c.birth_tick=1;
        c.x=50;c.y=30;c.health=100;c.hunger=6;c.intelligence=50;
        auto& t=w->tiles[30*width+50];t.food=30;t.water=0;
        const auto id=skills::Id::gathering;
        const auto rate=skills::learning_rate(c,w->tick);
        check(portable::gather(*w,c)&&c.carried.food==1&&t.food==29,
              "actual paid food collection");
        check(skills::experience(c.skills,id)==rate,"successful gathering earns skill XP");
        c.action=Action::idle;
        check(!portable::gather(*w,c)&&skills::experience(c.skills,id)==rate,
              "use-first prevents duplicate harvest and XP");
        check(skills::award(c.skills,id,60000),"master fixture");
        auto* entry=skills::find(c.skills,id);entry->remainder=15;
        c.hunger=12;
        check(portable::take(*w,c,c,false),"consume existing portion");
        c.hunger=6;
        check(portable::gather(*w,c)&&c.carried.food==1&&t.food==28,
              "master cannot bypass use-first food restriction");
        check(entry->remainder==15&&portable::valid_ledger(*w),"no fabricated yield or stock");
        auto& watcher=w->founders[0];watcher.x=50;watcher.y=30;
        watcher.action=Action::idle;watcher.hunger=6;watcher.thirst=0;
        check(portable::gather(*w,watcher),"legacy founding collection fixture");
        check(skills::experience(watcher.skills,id)==0,"Watchers gain no mortal skill");
        check(portable::valid_ledger(*w),"all debits reconciled");
        std::cout<<"PASS: use-first gathering skill progression and real stock conservation\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
