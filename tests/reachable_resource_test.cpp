#define PG_LAB_SANCTUARY_RESOURCE_FIX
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

        // Raw mapped freshwater is not automatically potable. Until a
        // qualified water-quality/treatment state exists, Pixels cannot drink it.
        for(auto& t:w.tiles){t.water=0;t.food=0;t.surface=Surface::land;t.water_body_id=0;}
        auto& river=w.tiles[20*width+20];
        river.surface=Surface::river;river.water_body_id=2;river.water=9;
        f.x=20;f.y=19;f.hunger=0;f.thirst=12;f.action=Action::idle;
        const auto river_thirst=f.thirst;
        check(!find_resource(w,f,true).found,"raw river water is not a potable search result");
        check(!consume_resource(w,f,20,19,true)&&river.water==9&&f.thirst==river_thirst,
              "raw river water cannot satisfy thirst from the bank");
        check(!consume_resource(w,f,20,20,true)&&river.water==9,
              "Pixel cannot consume directly from a river tile");

        auto& lake=w.tiles[40*width+40];
        lake.surface=Surface::lake;lake.water_body_id=3;lake.water=6;
        f.x=40;f.y=39;f.thirst=12;f.action=Action::idle;
        check(!find_resource(w,f,true).found,"raw lake water is not a potable search result");
        check(!consume_resource(w,f,40,39,true)&&lake.water==6&&f.thirst==12,
              "raw lake water cannot satisfy thirst from the bank");
        check(!consume_resource(w,f,40,40,true)&&lake.water==6,
              "Pixel cannot consume directly from a lake tile");

        // An adversarial positive stock value on an ocean tile remains saltwater.
        auto& ocean=w.tiles[50*width+50];
        ocean.surface=Surface::ocean;ocean.water_body_id=4;ocean.water=7;
        f.x=50;f.y=49;f.thirst=12;f.action=Action::idle;
        check(!find_resource(w,f,true).found,"ocean is never a potable search result");
        check(!consume_resource(w,f,50,49,true)&&ocean.water==7&&f.thirst==12,
              "ocean shoreline cannot debit saltwater or relieve thirst");
        check(!consume_resource(w,f,50,50,true)&&ocean.water==7,
              "Pixel cannot drink by targeting the ocean tile directly");

        // Existing local land-water stock remains the current simplified supply.
        auto& local=w.tiles[30*width+30];local.water=2;
        f.x=30;f.y=30;f.thirst=12;f.action=Action::idle;
        check(consume_resource(w,f,30,30,true)&&local.water==1&&f.thirst==0,
              "existing land-water stock remains consumable");
        // A one-tile sanctuary is the only land opening in a river wall.
        // Geometric proximity is not accessibility, even for food on land.
        for(auto& t:w.tiles){t.water=0;t.food=0;t.surface=Surface::land;t.water_body_id=0;}
        for(unsigned y=0;y<height;++y)if(y!=10){
            auto& t=w.tiles[y*width+11];t.surface=Surface::river;t.water_body_id=1;
        }
        w.tiles[10*width+11].water=9; // Eden itself
        w.tiles[10*width+12].water=5; // outside, across Eden
        w.tiles[10*width+7].water=3; // legal alternative
        f.x=10;f.y=10;
        founder_policy::Sanctuary eden{11,10,1,1};
        {
            SanctuaryMovementScope scope{w,&eden};
            auto accessible=find_resource(w,f,true);
            check(accessible.found&&accessible.x==7&&accessible.y==10,
                  "forbidden Eden stock cannot shadow accessible water");
            w.tiles[10*width+7].water=0;
            check(!find_resource(w,f,true).found&&!find_distant_resource(w,f.x,f.y,true).found,
                  "cannot traverse Eden to outside stock");
            check(!find_local_resource(w,10,10,[](std::size_t i,const Tile&) noexcept {
                return i==10*width+12;
            },8).found,"generic reachability cannot falsely admit family partner across Eden");
            auto& crossing=w.tiles[12*width+11];
            crossing.surface=Surface::land;crossing.water_body_id=0;
            check(!find_resource(w,10,10,true,5).found,"legal detour costs six steps");
            accessible=find_resource(w,10,10,true,6);
            check(accessible.found&&accessible.x==12&&accessible.y==10,"legal detour admitted");
            f.x=11;f.y=10;
            accessible=find_resource(w,f,true);
            check(accessible.found&&accessible.x==12&&accessible.y==10,
                  "exit from Eden remains legal");
        }
        f.x=10;f.y=10;
        check(find_resource(w,f,true).x==11,"scope restored; no sanctuary rule without footprint");
        for(auto v:w.surface_visited)check(!v,"all sanctuary search scratch cleared");
        std::cout<<"PASS reachable land water, Eden directed boundary, freshwater safety and scratch reset\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
