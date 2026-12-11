// Compile the real unified care transaction and its observer. The unrelated
// conflict parameters select an existing compile profile; no conflict runs.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_engine_cli.hpp"
#include "../tools/lab_guardianship_evidence.hpp"
#include <filesystem>
#include <iostream>

using namespace genesis;
struct FixtureDirectory {
    std::string path="/tmp/pg-guardian-XXXXXX";
    FixtureDirectory(){if(!::mkdtemp(path.data()))throw std::runtime_error("fixture directory");}
    ~FixtureDirectory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
int main(){
    FixtureDirectory folder;
    auto world=std::make_unique<World>();auto& w=*world;
    w.tick=20*ticks_per_year;w.next_citizen_id=7;w.descendant_count=2;
    auto& c=w.descendants[0];c.id=5;c.parent1=3;c.parent2=4;c.birth_tick=w.tick-10;
    c.x=50;c.y=30;c.thirst=24;
    auto& tile=w.tiles[30*width+50];tile.surface=Surface::land;
    auto& adult=w.descendants[1];adult.id=6;adult.x=50;adult.y=30;adult.health=100;
    auto& other=w.founders[0];other.id=1;other.x=50;other.y=30;other.health=100;
    const auto prefix=folder.path+"/world";
    const auto tick=w.tick;
    {
        lab::GuardianshipEvidence evidence(prefix);
        if(give_care(w,adult,&c)||c.guardian_id)return 1;
        tile.water=3;
        if(!give_care(w,adult,&c)||c.guardian_id!=6||tile.water!=2)return 2;
        ++w.tick;c.action=Action::idle;c.thirst=24;
        if(!give_care(w,other,&c)||c.guardian_id!=6||tile.water!=1)return 3;
        // Emulate the former guardian no longer in the live array.
        --w.descendant_count;
        ++w.tick;c.action=Action::idle;c.thirst=24;other.action=Action::idle;
        if(!give_care(w,other,&c)||c.guardian_id!=1||tile.water)return 4;
        evidence.flush();
    }
    std::ifstream csv(prefix+".guardianship.csv");
    const std::string actual(std::istreambuf_iterator<char>(csv),{});
    const auto expected="tick,child_id,previous_guardian_id,guardian_id,care\n"+
        std::to_string(tick)+",5,0,6,water\n"+std::to_string(tick+2)+",5,6,1,water\n";
    if(actual!=expected)return 5;
    std::cout<<"PASS: actual guardian assignment and replacement; no failed or routine care receipts\n";
}
