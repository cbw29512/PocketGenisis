#include "../benchmarks/elecrow/observer_telemetry.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try{
        auto w=std::make_unique<World>();
        initialize(*w,42);
        for(auto& t:w->tiles)t=Tile{};
        w->tiles[0]={10,20,30,40};
        w->tick=9007199254740993ULL;
        w->descendant_count=1;
        auto& child=w->descendants[0];
        child.id=3;child.birth_tick=w->tick-10*ticks_per_year;
        w->archive_count=2;
        w->archive[0].cause=DeathCause::childbirth;
        w->archive[1].cause=DeathCause::disease;
        w->lost_gestations=2;
        storage::world_identity::Uuid entropy{};entropy[0]=1;
        auto id=storage::world_identity::make(entropy,0,false);
        char out[observer::telemetry_capacity]{};
        const auto before=w->streams[reproduction].state;
        const auto n=observer::telemetry_json(out,sizeof(out),*w,id,9,1);
        const std::string expected=
          "{\"schema_version\":1,\"rules_version\":1,\"world_id\":\"01000000000040008000000000000000\",\"official\":false,"
          "\"tick\":\"9007199254740993\",\"checkpoint_generation\":\"9\",\"history_scope\":\"resident\","
          "\"founder_count\":2,\"living_descendants\":1,\"recorded_deaths\":2,"
          "\"recorded_live_births\":2,\"fatal_births\":1,\"active_pregnancies\":0,"
          "\"lost_gestations\":\"2\",\"life_stages\":[0,1,0,0,0],"
          "\"death_causes\":[0,0,0,1,1,0],\"unknown_deaths\":0,"
          "\"food\":\"10\",\"water\":\"30\",\"wood\":\"20\",\"stone\":\"40\"}";
        check(n==expected.size()&&out==expected,"exact snapshot contract");
        check(w->streams[reproduction].state==before&&w->tick==9007199254740993ULL,"projection never advances world");
        check(!observer::telemetry_json(out,5,*w,id,9,1)&&!out[0],"truncation fails closed");
        check(!observer::telemetry_json(out,sizeof(out),*w,id,0,1),"invalid generation");
        check(!observer::telemetry_json(out,sizeof(out),*w,{},9,1),"invalid identity");
        check(!observer::telemetry_json(nullptr,0,*w,id,9,1),"null buffer");
        w->archive_count=w->archive.size()+1;
        check(!observer::telemetry_json(out,sizeof(out),*w,id,9,1),"invalid history bounds");
        std::cout<<"PASS telemetry exact snapshot, 64-bit clock, counts, identity and bounds\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
