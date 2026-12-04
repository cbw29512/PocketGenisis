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
        std::cout<<"PASS reachable resources, actual water debit, path radius and scratch reset\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
