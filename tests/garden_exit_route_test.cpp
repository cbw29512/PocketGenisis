#define PG_PHYSICAL_SURFACE_PROBE
#define PG_GARDEN_SANCTUARY_PROBE
#include "../core/garden_tick.hpp"
#include <cassert>
#include <cstdio>

using namespace genesis;
static Citizen adult(std::uint64_t id,std::uint16_t x,std::uint16_t y){
    Citizen c{};c.id=id;c.x=x;c.y=y;c.health=100;c.birth_tick=1;
    c.lifespan_years=70;c.action=Action::idle;return c;
}
static void land_world(World& w){
    initialize(w,42);w.surface_rules=physical_surface_rules_id;
    for(auto& tile:w.tiles){tile.surface=Surface::land;tile.water_body_id=0;}
}
int main(){
    World w{};land_world(w);
    w.tick=18*ticks_per_year+1;
    founder_policy::Sanctuary s{0,0,1,1,founder_policy::Phase::observing};
    w.descendants[0]=adult(3,0,0);w.descendant_count=1;
    // Eden's east tile is ocean. South remains a valid land exit.
    w.tiles[1].surface=Surface::ocean;w.tiles[1].water_body_id=1;
    assert(garden::enforce_boundary(w,s));
    assert(w.descendants[0].x==0&&w.descendants[0].y==1);
    assert(!founder_policy::contains(s,w.descendants[0].x,w.descendants[0].y));
    assert(!w.movement_sanctuary);

    World blocked{};land_world(blocked);
    blocked.tick=18*ticks_per_year+1;
    blocked.descendants[0]=adult(3,0,0);blocked.descendant_count=1;
    blocked.tiles[1].surface=Surface::ocean;blocked.tiles[1].water_body_id=1;
    blocked.tiles[width].surface=Surface::ocean;blocked.tiles[width].water_body_id=2;
    assert(!garden::enforce_boundary(blocked,s));
    assert(blocked.descendants[0].x==0&&blocked.descendants[0].y==0);
    assert(!blocked.movement_sanctuary);
    std::puts("PASS Eden departure selects reachable land and never teleports");
}
