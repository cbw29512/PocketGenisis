#include "../core/land_movement.hpp"
#include "../core/construction.hpp"
#include <stdexcept>
#include <cstdlib>
#include <iostream>

using namespace genesis;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}

int main() {
    try {
    World world{};
    world.surface_rules=physical_surface_rules_id;
    world.tiles[0].surface=Surface::land;
    world.tiles[1].surface=Surface::ocean;
    world.tiles[1].water_body_id=1;
    world.tiles[width].surface=Surface::river;
    world.tiles[width].water_body_id=2;

    Citizen pixel{};
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(!move_toward(world,pixel,2,0)&&pixel.x==0&&pixel.y==0,
          "ordinary walking cannot enter ocean");
    check(!construction::buildable_surface(world,1),
          "buildings cannot be placed on ocean");
    world.tiles[1].surface=Surface::land;
    world.tiles[1].water_body_id=0;
    check(move_toward(world,pixel,0,2)&&pixel.x==1&&pixel.y==0&&
          land_walkable(world,pixel.x,pixel.y),
          "ordinary land movement takes the required first detour step");
    for(unsigned step=0;step<4&&!(pixel.x==0&&pixel.y==2);++step){
        const int x=pixel.x,y=pixel.y;
        check(move_toward(world,pixel,0,2)&&land_walkable(world,pixel.x,pixel.y)&&
              std::abs(int(pixel.x)-x)+std::abs(int(pixel.y)-y)==1,
              "each detour move is one safe cardinal step");
    }
    check(pixel.x==0&&pixel.y==2,"detour actually reaches target");
    // The next independent fixture starts at the origin, not where the
    // preceding detour ended.
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    world.tiles[width].surface=Surface::land;
    world.tiles[width].water_body_id=0;
    check(move_toward(world,pixel,0,2)&&pixel.y==1&&pixel.action==Action::move,
          "ordinary movement advances one land tile");
    world.tiles[width].surface=Surface::ocean;
    world.tiles[width].water_body_id=3;
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(!move_toward(world,pixel,0,1)&&pixel.x==0&&pixel.y==0,
          "ordinary walking cannot step from shore into water");

    world.tiles[width].surface=Surface::land;
    world.tiles[width].water_body_id=0;
    // Adjacent fast path still respects the one-way Eden boundary.
    founder_policy::Sanctuary sanctuary{1,0,1,1};
    {
        SanctuaryMovementScope scope{world,&sanctuary};
        pixel.x=0;pixel.y=0;pixel.action=Action::idle;
        check(!move_toward(world,pixel,1,0)&&pixel.x==0&&pixel.action==Action::idle,
              "adjacent destination cannot enter Eden");
        pixel.x=1;pixel.y=0;
        check(move_toward(world,pixel,0,0)&&pixel.x==0&&pixel.y==0&&
              pixel.action==Action::move,"adjacent legal exit remains a single step");
    }
    for(auto value:world.surface_visited)check(!value,"adjacent path leaves scratch clear");
    world.surface_rules=0;
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(move_toward(world,pixel,2,2)&&pixel.x==1&&pixel.y==0,
          "legacy worlds retain their prior movement policy");

    // A longer river wall forces a real detour to its only land gap.
    World detour{};
    detour.surface_rules=physical_surface_rules_id;
    for(int y=0;y<height;++y)if(y!=12){
        auto& tile=detour.tiles[std::size_t(y)*width+5];
        tile.surface=Surface::river;tile.water_body_id=1;
    }
    Citizen walker{};walker.x=4;walker.y=10;
    for(unsigned step=0;step<12&&!(walker.x==6&&walker.y==10);++step)
        check(move_toward(detour,walker,6,10),"bounded pathfinder finds the land gap");
    check(walker.x==6&&walker.y==10&&land_walkable(detour,walker.x,walker.y),
          "Pixel reaches destination without entering water");

    world.surface_rules=2;
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(!move_toward(world,pixel,1,0),
          "unknown physical-surface rules fail closed");
    check(!construction::buildable_surface(world,0),
          "unknown physical-surface rules reject new construction");
    std::cout<<"PASS land movement, complete detours and legacy compatibility\n";
    return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
