// Exercise fish hydration through the integrated world's real survival tick.
// The scenario seeds one finite fish stock at a valid freshwater shoreline;
// it does not alter the production world initializer or add resources to a run.
#include "../../tools/lab_full_profile.hpp"
#include "../../storage/lab_full_checkpoint.hpp"
#include <array>
#include <iostream>
#include <stdexcept>
using namespace genesis;
namespace codec=storage::lab_full_checkpoint;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("expected seed");
        const auto seed=std::stoull(argv[1]);
        integrated::Simulation sim;
        check(sim.create(seed),"integrated world creation");
        auto& state=const_cast<integrated::State&>(sim.state());
        auto& world=state.world;
        constexpr int dx[]={-1,1,0,0},dy[]={0,0,-1,1};
        std::size_t shore=state.fish.cells.size(),water=state.fish.cells.size();
        for(std::size_t i=0;i<world.tiles.size()&&shore==state.fish.cells.size();++i){
            const auto& bank=world.tiles[i];
            if(bank.surface!=Surface::land||bank.water_body_id)continue;
            const int x=static_cast<int>(i%width),y=static_cast<int>(i/width);
            for(unsigned d=0;d<4;++d){
                const int nx=x+dx[d],ny=y+dy[d];
                if(nx<0||nx>=width||ny<0||ny>=height)continue;
                const auto j=static_cast<std::size_t>(ny)*width+static_cast<std::size_t>(nx);
                const auto surface=world.tiles[j].surface;
                if((surface==Surface::river||surface==Surface::lake)&&
                   world.tiles[j].water_body_id&&hydrology::wet(state.drainage.cells[j])&&
                   state.fish.cells[j].habitat){
                    shore=i;water=j;break;
                }
            }
        }
        check(shore<world.tiles.size()&&water<world.tiles.size(),"seed has a land-accessible freshwater bank");
        auto& fish=state.fish.cells[water];
        const unsigned previous=fish.fish;
        if(!previous){fish.fish=2;state.fish.initial+=2;}
        auto& pixel=world.founders[0];
        pixel.x=static_cast<std::uint16_t>(shore%width);
        pixel.y=static_cast<std::uint16_t>(shore/width);
        pixel.health=100;
        pixel.hunger=12;
        pixel.thirst=10;
        pixel.action=Action::idle;
        world.tiles[shore].food=0;
        world.tiles[shore].water=0;
        check(integrated::valid(state),"seeded shoreline scenario remains valid");
        const auto before_caught=state.fish.caught;
        check(sim.step(60),"integrated annual-cadence tick");
        const auto& after=sim.state();
        const auto& fed=after.world.founders[0];
        check(after.fish.caught==before_caught+1,"one adjacent fish was actually caught");
        check(fed.action==Action::eat&&fed.hunger==1,"paid fish meal satisfies hunger once");
#ifdef PG_FOOD_MOISTURE_PROBE
        check(fed.thirst==8,"candidate fish moisture reduces thirst by three points");
#else
        check(fed.thirst==11,"control fish meal does not receive candidate moisture");
#endif
        check(freshwater::valid(after.fish),"fish stock ledger conserves catch");
        const auto bytes=codec::encode(after);
        const auto snapshot=codec::decode(bytes);
        integrated::Simulation restored;
        check(snapshot&&codec::install(restored,*snapshot),"scenario checkpoint restore");
        check(restored.state().fish.caught==after.fish.caught&&
              restored.state().world.founders[0].thirst==fed.thirst,
              "checkpoint preserves the paid fish and hydration result");
        std::cout<<"PASS shoreline fish meal seed="<<seed
                 <<" fish_tile="<<water<<" thirst="<<unsigned(fed.thirst)
                 <<" rules="<<codec::rules<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL shoreline fish hydration: "<<e.what()<<'\n';return 1;}
}
