// Compile the unified housing evidence observer without running the model.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_engine_cli.hpp"
#include "../tools/lab_residence_evidence.hpp"
#include <filesystem>
#include <iostream>
using namespace genesis;
struct FixtureDirectory {
    std::string path="/tmp/pg-residence-XXXXXX";
    FixtureDirectory(){if(!::mkdtemp(path.data()))throw std::runtime_error("fixture directory");}
    ~FixtureDirectory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
int main(){
    FixtureDirectory folder;
    auto world=std::make_unique<World>();auto& w=*world;
    w.tick=20*ticks_per_year;w.next_citizen_id=5;w.descendant_count=2;
    auto& a=w.descendants[0];auto& b=w.descendants[1];
    a.id=3;b.id=4;a.birth_tick=b.birth_tick=1;a.health=b.health=100;
    a.x=b.x=50;a.y=b.y=30;
    construction::State sites{};infrastructure::Shelters conditions{};housing::State homes{};
    const auto slot=unsigned(construction::hut);
    const auto tile=construction::location(a);
    sites.sites[slot]={construction::Stage::complete,tile,0,40,w.tick-40,w.tick,w.tick};
    if(!infrastructure::sync_shelters(conditions,sites,w.tick))return 1;
    const auto prefix=folder.path+"/world";
    const auto claimed=w.tick;
    {
        lab::ResidenceEvidence evidence(prefix);
        if(!housing::admit(w,sites,conditions,homes,slot,a)||
           !housing::admit(w,sites,conditions,homes,slot,b)||
           housing::admit(w,sites,conditions,homes,slot,b))return 2;
        b.x=65;++w.tick;
        housing::reconcile(w,sites,conditions,homes);
        if(housing::occupied(homes,slot)!=2)return 3;
        w.tick=claimed+housing::absence_grace;
        housing::reconcile(w,sites,conditions,homes);
        if(housing::home(homes,b.id)>=0||housing::home(homes,a.id)!=int(slot))return 4;
        ++w.tick;conditions[slot].remaining=0;
        housing::reconcile(w,sites,conditions,homes);
        if(housing::occupied(homes,slot)!=0)return 5;
        evidence.flush();
    }
    std::ifstream csv(prefix+".residence.csv");
    const std::string actual(std::istreambuf_iterator<char>(csv),{});
    const auto slot_field=","+std::to_string(slot)+","+std::to_string(claimed)+",";
    const auto expected="tick,pixel_id,site_slot,since_tick,event\n"+
        std::to_string(claimed)+",3"+slot_field+"admitted\n"+
        std::to_string(claimed)+",4"+slot_field+"admitted\n"+
        std::to_string(claimed+housing::absence_grace)+",4"+slot_field+"absence\n"+
        std::to_string(claimed+housing::absence_grace+1)+",3"+slot_field+"unusable\n";
    if(actual!=expected)return 6;
    std::cout<<"PASS: residence claims, no duplicate or routine event, absence and unusable release\n";
}
