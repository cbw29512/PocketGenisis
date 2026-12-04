#define PG_INFANT_CARE_PROBE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_REALISTIC_GESTATION_PROBE
#include "../storage/integrated_checkpoint.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        static_assert(gestation_ticks==31500,"calibrated biological duration");
        namespace cp=storage::integrated_checkpoint;
        static_assert(cp::version==10&&cp::rules==20,"shoreline freshwater physical-surface rules");
        auto initial=std::make_unique<integrated::Simulation>();
        check(initial->create(42),"create");
        auto s=std::make_unique<integrated::State>(initial->state());
        auto& w=s->world;
        w.founders[1].x=w.founders[0].x;w.founders[1].y=w.founders[0].y;
        auto& tile=w.tiles[construction::location(w.founders[0])];
        tile.food=100;tile.water=100;
        s->cadence=60;s->laws=world_step::persistable_laws(s->cadence);
        // Use the real conception transaction with bounded deterministic
        // opportunities. No fabricated due date or injected infant.
        for(unsigned i=1;i<=100&&!w.pregnancy_count;++i){
            w.tick=600*i;attempt_conception(w);
        }
        check(w.pregnancy_count==1,"actual conception");
        const auto due=w.pregnancies[0].due_tick;
        check(due==w.tick+31500,"due date");
        check(valid_gestations(w),"valid pregnancy");
        auto fixture=std::make_unique<integrated::Simulation>();
        check(fixture->restore(*s,{}),"restore pregnant fixture");
        const auto bytes=cp::encode(*fixture,1);
        auto restored=cp::decode(bytes);
        check(restored.simulation&&cp::encode(*restored.simulation,1)==bytes,"pregnancy checkpoint");
        auto previous=bytes;previous[6]=18;previous[7]=0;
        const auto crc=storage::crc32(previous,previous.size()-4);
        for(unsigned i=0;i<4;++i)previous[previous.size()-4+i]=static_cast<std::uint8_t>(crc>>(8*i));
        check(!cp::decode(previous).simulation,"reject old rules");
        // Test the actual lifecycle boundary without ecology intervening.
        w.tick=due-1;update_lifecycle(w);
        check(w.pregnancy_count==1&&w.next_citizen_id==3,"no early delivery");
        w.tick=due;update_lifecycle(w);
        check(w.pregnancy_count==0&&w.next_citizen_id==4,"delivery on due tick");
        check(w.descendant_count+w.archive_count==1,"one recorded birth");
        std::cout<<"PASS calibrated 31500-tick gestation, actual conception, due boundary and rules isolation\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
