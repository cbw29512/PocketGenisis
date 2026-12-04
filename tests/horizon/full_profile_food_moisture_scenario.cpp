// Full-engine shoreline transaction: ocean fish are harvestable from land,
// but the same saltwater tile can never satisfy a drinking-water debit.
#include "../../tools/lab_full_profile.hpp"
#include "../../storage/lab_full_checkpoint.hpp"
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
        std::size_t shore=world.tiles.size(),ocean=world.tiles.size();
        for(std::size_t i=0;i<world.tiles.size()&&shore==world.tiles.size();++i){
            const auto& bank=world.tiles[i];
            if(bank.surface!=Surface::land||bank.water_body_id)continue;
            const int x=static_cast<int>(i%width),y=static_cast<int>(i/width);
            for(unsigned d=0;d<4;++d){
                const int nx=x+dx[d],ny=y+dy[d];
                if(nx<0||nx>=width||ny<0||ny>=height)continue;
                const auto j=static_cast<std::size_t>(ny)*width+static_cast<std::size_t>(nx);
                if(world.tiles[j].surface==Surface::ocean&&world.tiles[j].water_body_id&&
                   state.fish.cells[j].habitat&&state.fish.cells[j].fish&&
                   !state.wild.tiles[i].meat){
                    shore=i;ocean=j;break;
                }
            }
        }
        check(shore<world.tiles.size()&&ocean<world.tiles.size(),
              "seed has a land-accessible ocean fishing bank");
        std::uint64_t marine_stock=0,freshwater_stock=0;
        unsigned marine_tiles=0;
        for(const auto& cell:state.fish.cells) {
            if(cell.habitat==freshwater::marine_habitat) {
                ++marine_tiles;
                check(cell.fish>=6&&cell.fish<=8,"each ocean habitat starts with 6-8 fish");
                marine_stock+=cell.fish;
            }else if(cell.habitat==freshwater::freshwater_habitat)freshwater_stock+=cell.fish;
        }
        check(marine_tiles>0,"world has marine habitat tiles");
        check(marine_stock>freshwater_stock&&freshwater_stock>0,
              "ocean starts with more fish than populated freshwater habitats");
        check(state.fish.cells[ocean].habitat==freshwater::marine_habitat,
              "ocean tile is classified as marine, not freshwater");
        check(freshwater::available_from_shore(world,state.fish,shore),
              "ocean fish are searchable from shore");
        auto& pixel=world.founders[0];
        pixel.x=static_cast<std::uint16_t>(shore%width);
        pixel.y=static_cast<std::uint16_t>(shore/width);
        pixel.health=100;pixel.hunger=12;pixel.thirst=10;pixel.action=Action::idle;
        world.tiles[shore].food=0;
        auto& saltwater=world.tiles[ocean];
        const auto original_saltwater_stock=saltwater.water;
        saltwater.water=7;
        const auto thirst_before_saltwater=pixel.thirst;
        check(!consume_resource(world,pixel,static_cast<int>(ocean%width),
              static_cast<int>(ocean/width),true),"saltwater cannot be consumed as drinking water");
        check(saltwater.water==7&&pixel.thirst==thirst_before_saltwater,
              "rejected saltwater debit changes neither stock nor thirst");
        const auto drinking_target=find_resource(world,pixel,true);
        if(drinking_target.found){
            const auto target=static_cast<std::size_t>(drinking_target.y)*width+
                              static_cast<std::size_t>(drinking_target.x);
            check(world.tiles[target].surface!=Surface::ocean,
                  "ordinary drinking search never selects ocean tiles");
        }
        saltwater.water=original_saltwater_stock;
        const auto before_caught=state.fish.caught;
        wildlife::MealPolicy food{{state.knowledge,state.sites,state.reserve,state.cooked},
                                  state.wild,state.ecology,&state.fish};
        check(consume_with_reserve(world,pixel,pixel,false,food),
              "one ocean fish is caught and consumed from shore");
        check(state.fish.caught==before_caught+1&&pixel.action==Action::eat&&
              pixel.hunger==0,"paid ocean fish meal satisfies hunger once");
        check(pixel.x==shore%width&&pixel.y==shore/width&&
              world.tiles[shore].surface==Surface::land&&world.tiles[shore].water_body_id==0,
              "Pixel remains on its land bank while fishing");
#ifdef PG_FOOD_MOISTURE_PROBE
        check(pixel.thirst==7,"candidate fish meal applies intrinsic food moisture");
#else
        check(pixel.thirst==10,"control fish meal has no candidate moisture bonus");
#endif
        const auto fish_meal_thirst=pixel.thirst;
        const auto fish_meal_action=pixel.action;

        // Raw freshwater surface stock is not automatically potable. Find a
        // real river/lake bank and prove it cannot bypass a missing safety state.
        std::size_t raw_bank=world.tiles.size(),raw_source=world.tiles.size();
        for(std::size_t i=0;i<world.tiles.size()&&raw_bank==world.tiles.size();++i){
            const auto& bank=world.tiles[i];
            if(bank.surface!=Surface::land||bank.water_body_id)continue;
            const int x=static_cast<int>(i%width),y=static_cast<int>(i/width);
            for(unsigned d=0;d<4;++d){
                const int nx=x+dx[d],ny=y+dy[d];
                if(nx<0||nx>=width||ny<0||ny>=height)continue;
                const auto j=static_cast<std::size_t>(ny)*width+static_cast<std::size_t>(nx);
                const auto& source=world.tiles[j];
                if((source.surface==Surface::river||source.surface==Surface::lake)&&
                   source.water_body_id&&source.water){
                    raw_bank=i;raw_source=j;break;
                }
            }
        }
        check(raw_bank<world.tiles.size()&&raw_source<world.tiles.size(),
              "generated world has a stocked raw freshwater body");
        auto& raw_bank_tile=world.tiles[raw_bank];
        auto& raw_source_tile=world.tiles[raw_source];
        const auto original_bank_stock=raw_bank_tile.water;
        const auto raw_source_stock=raw_source_tile.water;
        raw_bank_tile.water=0;
        pixel.x=static_cast<std::uint16_t>(raw_bank%width);
        pixel.y=static_cast<std::uint16_t>(raw_bank/width);
        pixel.hunger=0;pixel.thirst=12;pixel.action=Action::idle;
        check(!consume_resource(world,pixel,pixel.x,pixel.y,true)&&
              raw_source_tile.water==raw_source_stock&&pixel.thirst==12,
              "raw river/lake stock cannot satisfy thirst without potable-water safety");
        check(!consume_resource(world,pixel,static_cast<int>(raw_source%width),
              static_cast<int>(raw_source/width),true)&&raw_source_tile.water==raw_source_stock,
              "Pixel cannot drink directly from a raw water tile");
        raw_bank_tile.water=original_bank_stock;
        pixel.x=static_cast<std::uint16_t>(shore%width);
        pixel.y=static_cast<std::uint16_t>(shore/width);
        pixel.hunger=0;pixel.thirst=fish_meal_thirst;pixel.action=fish_meal_action;

        // The fixture temporarily relocates a Founder to exercise shoreline
        // resource debits. Restore the Watcher to the canonical Garden tile
        // before validating or checkpointing the integrated world.
        pixel.x=state.garden.sanctuary.x;
        pixel.y=state.garden.sanctuary.y;
        check(freshwater::valid_for_world(state.fish,world,state.drainage),
              "marine and freshwater habitat ledgers remain valid");
        check(sim.configure_cadence(60),"bind full-engine checkpoint cadence");
        const auto bytes=codec::encode(sim.state());
        const auto snapshot=codec::decode(bytes);
        integrated::Simulation restored;
        check(snapshot&&codec::install(restored,*snapshot),"ocean meal checkpoint restore");
        check(restored.state().fish.caught==state.fish.caught&&
              restored.state().world.founders[0].thirst==pixel.thirst,
              "checkpoint preserves marine catch and fish-meal hydration result");
        std::cout<<"PASS ocean fish seed="<<seed
                 <<" fish_tile="<<ocean<<" marine_tiles="<<marine_tiles
                 <<" thirst="<<unsigned(fish_meal_thirst)<<" rules="<<codec::rules<<"\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL ocean shoreline rules: "<<e.what()<<'\n';return 1;}
}
