// Diagnostic evidence for the intentionally changed physical-surface profile.
// Never replace golden expectations in this program: it emits a separate
// candidate record only after validating the actual checkpoint and replay.
#include "../../storage/integrated_checkpoint.hpp"
#include <cstdint>
#include <array>
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace codec=storage::integrated_checkpoint;
static_assert(codec::version==3,"physical surface and freshwater shoreline checkpoint identity");
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
static std::uint64_t digest(const std::vector<std::uint8_t>& bytes) noexcept {
    std::uint64_t hash=14695981039346656037ull;
    for(auto b:bytes){hash^=b;hash*=1099511628211ull;}
    return hash;
}
int main(){
    try{
        for(auto seed:{1ull,2ull,5ull,42ull}){
            auto sim=std::make_unique<integrated::Simulation>();
            check(sim->create(seed),"create candidate");
            std::size_t reported=0;
            const auto observe_deaths=[&](){
                const auto& world=sim->state().world;
                while(reported<world.archive_count){
                    const auto& record=world.archive[reported++];
                    const auto& child=record.citizen;
                    const auto age=record.death_tick-child.birth_tick;
                    const auto index=std::size_t(child.y)*width+child.x;
                    check(index<world.tiles.size(),"death location in bounds");
                    const auto& tile=world.tiles[index];
                    unsigned local_water=0;
                    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){
                        if(std::abs(dx)+std::abs(dy)>1)continue;
                        const int x=int(child.x)+dx,y=int(child.y)+dy;
                        if(land_walkable(world,x,y))
                            local_water+=world.tiles[std::size_t(y)*width+x].water;
                    }
                    unsigned parents_alive=0,parents_near=0;
                    for(auto id:{child.parent1,child.parent2}){
                        const auto* parent=live_citizen(world,id);
                        if(parent){
                            ++parents_alive;
                            parents_near+=distance_between(*parent,child)<=1;
                        }
                    }
                    std::cout<<"TERRAIN_DEATH seed="<<seed<<" rules="<<codec::rules
                             <<" id="<<child.id<<" tick="<<record.death_tick
                             <<" age_ticks="<<age<<" stage="<<unsigned(life_stage(child,record.death_tick))
                             <<" cause="<<unsigned(record.cause)<<" thirst="<<unsigned(child.thirst)
                             <<" hunger="<<unsigned(child.hunger)<<" tile_water="<<tile.water
                             <<" adjacent_land_water="<<local_water<<" living_parents="<<parents_alive
                             <<" nearby_parents="<<parents_near<<"\n";
                }
            };
            for(unsigned year=1;year<=3;++year){
                const auto end=std::uint64_t(year)*ticks_per_year;
                while(sim->state().world.tick<end){
                    check(world_step::step(*sim,60),"world step");
                    observe_deaths();
                }
                for(const auto& tile:sim->state().world.tiles)
                    if(tile.surface==Surface::ocean)
                        check(tile.water==0,"ocean never carries freshwater drinking stock");
                if(!integrated::valid(sim->state())) {
                    const auto& s=sim->state();
                    std::size_t ocean_tiles=0,ocean_water=0,ocean_food=0,ocean_wood=0,ocean_stone=0;
                    for(const auto& tile:s.world.tiles)if(tile.surface==Surface::ocean){
                        ++ocean_tiles;ocean_water+=tile.water;ocean_food+=tile.food;
                        ocean_wood+=tile.wood;ocean_stone+=tile.stone;
                    }
                    std::cerr<<"INTEGRATED_DIAG seed="<<seed<<" year="<<year
                        <<" terrain="<<terrain_probe::valid(s.terrain)
                        <<" population="<<valid_population(s.world)
                        <<" hydrology="<<hydrology::valid(s.drainage,s.terrain)
                        <<" minerals="<<terrain_resources::valid(s.minerals)
                        <<" wildlife="<<wildlife::valid(s.wild)
                        <<" fish="<<freshwater::valid(s.fish)
                        <<" fish_world="<<freshwater::valid_for_world(s.fish,s.world,s.drainage)
                        <<" surface="<<terrain_surface::valid(s.world,s.terrain,s.drainage)
                        <<" multi_field="<<multi_field::valid(s.farms)
                        <<" livestock="<<livestock::valid(s.animals)
                        <<" storage="<<storage::valid(s.reserve)
                        <<" cooking="<<cooking::valid(s.cooked)
                        <<" settlement="<<settlement::valid(s.home)
                        <<" irrigation="<<irrigation::valid(s.water)
                        <<" laws="<<world_step::compatible_persistable_laws(s.laws,s.cadence)
                        <<" ocean_tiles="<<ocean_tiles<<" ocean_water="<<ocean_water
                        <<" ocean_food="<<ocean_food<<" ocean_wood="<<ocean_wood
                        <<" ocean_stone="<<ocean_stone<<" tick="<<s.world.tick<<"\\n";
                }
                const auto bytes=codec::encode(*sim,1);
                check(!bytes.empty(),"checkpoint encoded");
                auto restored=codec::decode(bytes);
                check(restored.simulation&&restored.generation==1,"candidate checkpoint admitted");
                check(codec::encode(*restored.simulation,1)==bytes,"exact checkpoint roundtrip");
                const auto& world=sim->state().world;
                std::uint64_t food=0,water=0;
                for(const auto& tile:world.tiles){food+=tile.food;water+=tile.water;}
                std::array<std::uint64_t,7> deaths{};
                for(std::size_t j=0;j<world.archive_count;++j){
                    const auto cause=static_cast<unsigned>(world.archive[j].cause);
                    check(cause>0&&cause<deaths.size(),"archive cause valid");
                    ++deaths[cause];
                }
                std::cout<<"TERRAIN_CANDIDATE seed="<<seed<<" year="<<year
                         <<" rules="<<codec::rules<<" digest=0x"<<std::hex<<digest(bytes)<<std::dec
                         <<" living="<<world.descendant_count<<" archive="<<world.archive_count
                         <<" food="<<food<<" water="<<water<<" bytes="<<bytes.size()
                         <<" starvation="<<deaths[1]<<" dehydration="<<deaths[2]
                         <<" old_age="<<deaths[3]<<" childbirth="<<deaths[4]
                         <<" disease="<<deaths[5]<<" parental_childbirth="<<deaths[6]<<"\n";
                // Compare actual continuation, not just decoded bytes.
                for(unsigned i=0;i<60;++i){
                    check(world_step::step(*sim,60)&&world_step::step(*restored.simulation,60),
                          "restart continuation");
                    observe_deaths();
                }
                check(codec::encode(*sim,2)==codec::encode(*restored.simulation,2),
                      "exact restored continuation");
            }
        }
        std::cout<<"PASS 12 physical-surface candidate checkpoints and continuations\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<'\n';return 1;}
}
