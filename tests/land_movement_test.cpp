#include "../core/land_movement.hpp"
#include "../core/construction.hpp"
#include <stdexcept>

using namespace genesis;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}

int main() {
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
    check(!move_toward(world,pixel,0,2)&&pixel.x==0&&pixel.y==0,
          "ordinary walking cannot enter rivers");

    world.tiles[width].surface=Surface::land;
    world.tiles[width].water_body_id=0;
    check(move_toward(world,pixel,0,2)&&pixel.y==1&&pixel.action==Action::move,
          "ordinary movement advances one land tile");
    world.tiles[width].surface=Surface::ocean;
    world.tiles[width].water_body_id=3;
    pixel.action=Action::idle;
    check(!move_toward(world,pixel,0,2)&&pixel.y==1,
          "ordinary walking cannot step from shore into water");

    world.tiles[width].surface=Surface::land;
    world.tiles[width].water_body_id=0;
    world.surface_rules=0;
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(move_toward(world,pixel,2,0)&&pixel.x==1,
          "legacy worlds retain their prior movement policy");

    world.surface_rules=2;
    pixel.x=0;pixel.y=0;pixel.action=Action::idle;
    check(!move_toward(world,pixel,1,0),
          "unknown physical-surface rules fail closed");
    check(!construction::buildable_surface(world,0),
          "unknown physical-surface rules reject new construction");
    return 0;
}
