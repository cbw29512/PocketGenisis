#define PG_PHYSICAL_SURFACE_PROBE
#include "reachable_resource.hpp" // must compile without an incidental include order
#include "survival.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(){
    try {
        auto owner=std::make_unique<World>();auto& w=*owner;
        initialize(w,42);
        w.surface_rules=physical_surface_rules_id;
        for(auto& t:w.tiles){t.water=0;t.food=0;t.surface=Surface::land;t.water_body_id=0;}
        // A complete river separates a close source from the accessible bank.
        for(unsigned y=0;y<height;++y){
            auto& t=w.tiles[y*width+11];t.surface=Surface::river;t.water_body_id=1;
        }
        auto& f=w.founders[0];f.x=10;f.y=10;f.thirst=100;
        w.tiles[10*width+12].water=5;
        w.tiles[10*width+7].water=3;
        auto target=find_resource(w,f,true);
        check(target.found&&target.x==7&&target.y==10,"reachable stock wins over closer other bank");
        for(int x=9;x>=7;--x){
            act_survival(w,f);
            check(f.x==x&&f.y==10&&f.action==Action::move,"walk toward reachable water");
        }
        act_survival(w,f);
        check(f.action==Action::drink&&w.tiles[10*width+7].water==2,"actual water paid");
        check(w.tiles[10*width+12].water==5,"no debit across river");
        w.tiles[10*width+7].water=0;
        check(!find_resource(w,f,true).found,"disconnected stock not perceived as reachable");
        check(!find_distant_resource(w,f.x,f.y,true).found,"founder fallback respects topology");
        // Open a crossing on land; shortest walk is 9 steps, not Manhattan 5.
        auto& gap=w.tiles[12*width+11];gap.surface=Surface::land;gap.water_body_id=0;
        check(!find_resource(w,f.x,f.y,true,8).found,"path distance respects perception radius");
        check(find_distant_resource(w,f.x,f.y,true).found,"longer reachable path admitted");
        for(auto v:w.surface_visited)check(!v,"scratch cleared between queries");

        // A Pixel can reach a mapped river by standing on its adjacent land bank.
        for(auto& t:w.tiles){t.water=0;t.food=0;t.surface=Surface::land;t.water_body_id=0;}
        auto& river=w.tiles[20*width+20];
        river.surface=Surface::river;river.water_body_id=2;river.water=9;
        f.x=20;f.y=18;f.hunger=0;f.thirst=12;f.action=Action::idle;
        target=find_resource(w,f,true);
        check(target.found&&target.x==20&&target.y==19,
              "drinking search returns the reachable land bank, not the river tile");
        act_survival(w,f);
        check(f.x==20&&f.y==19&&f.action==Action::move&&river.water==9,
              "Pixel walks to the river bank without entering water");
        act_survival(w,f);
        check(f.action==Action::drink&&river.water==8,
              "one freshwater river unit is debited from the actual source");

        // Lake and pond-like sinks use the same freshwater shore transaction.
        auto& lake=w.tiles[40*width+40];
        lake.surface=Surface::lake;lake.water_body_id=3;lake.water=6;
        f.x=40;f.y=38;f.hunger=0;f.thirst=12;f.action=Action::idle;
        target=find_resource(w,f,true);
        check(target.found&&target.x==40&&target.y==39,
              "lake search selects adjacent land shoreline");
        act_survival(w,f);
        check(f.x==40&&f.y==39&&f.action==Action::move&&lake.water==6,
              "Pixel remains on land beside the lake");
        act_survival(w,f);
        check(f.action==Action::drink&&lake.water==5,
              "one freshwater lake unit is debited from the actual source");

        // Even an adversarial positive stock value on an ocean tile is saltwater.
        auto& ocean=w.tiles[50*width+50];
        ocean.surface=Surface::ocean;ocean.water_body_id=4;ocean.water=7;
        f.x=50;f.y=48;f.hunger=0;f.thirst=12;f.action=Action::idle;
        check(!find_resource(w,f,true).found,
              "drinking search never treats adjacent ocean as freshwater");
        f.x=50;f.y=49;
        const auto thirst_before=f.thirst;
        check(!consume_resource(w,f,50,49,true)&&ocean.water==7&&f.thirst==thirst_before,
              "ocean shoreline cannot debit saltwater or relieve thirst");
        check(!consume_resource(w,f,50,50,true)&&ocean.water==7,
              "Pixel cannot drink by targeting the ocean tile directly");

        std::cout<<"PASS reachable land water, river/lake shoreline drinking, ocean rejection and scratch reset\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
