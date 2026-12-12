// Controlled actual unified simulation, retained technology and durable survey.
#define PG_LAB_MVP_WIRING_EXPERIMENT
#define PG_CONFLICT_GATE_FACES 500
#define PG_CONFLICT_ESCALATION_FACES 500
#define PG_CONFLICT_MAX_DAMAGE 100
#include "../tools/lab_full_runner.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include <iostream>
#include <memory>
#include <stdexcept>
using namespace genesis;
namespace fs=std::filesystem;
namespace full=genesis::lab::full_engine;
namespace archive=storage::lab_full_archive_checkpoint;
namespace run=full::run_storage;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
int main(int argc,char** argv){
    try{
        if(argc!=2&&argc!=3)throw std::runtime_error("requires empty controlled evidence directory");
        const bool haul=argc==3&&std::string(argv[2])=="haul";
        const fs::path root=argv[1];check(fs::is_directory(root)&&fs::is_empty(root),"fixture directory");
        fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
        constexpr std::uint64_t seed=47,cadence=43200;
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"create actual planet");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& worker=state->world.descendants[0];
        unsigned tile=width*height,destination=width*height;
        // Only the fixture chooses a known hidden target; the runtime's
        // offer does not read the geological kind before actual completion.
        for(unsigned i=0;i<state->minerals.deposits.size();++i){
            const auto& d=state->minerals.deposits[i];
            if(terrain_resources::basic_survey_kind(d.kind)&&d.remaining>=2&&state->world.tiles[i].surface==Surface::land&&
               !founder_policy::contains(state->garden.sanctuary,i%width,i/width)) {
                if(haul){
                    if(d.remaining<12)continue;
                    for(auto dest:terrain_resources::neighbors(i))
                        if(dest<width*height&&state->world.tiles[dest].surface==Surface::land&&
                           !founder_policy::contains(state->garden.sanctuary,dest%width,dest/width)){
                            destination=dest;break;
                        }
                    if(destination>=width*height)continue;
                }
                tile=i;break;
            }
        }
        check(tile<width*height,"no fixture deposit");
        worker.x=tile%width;worker.y=tile/width;worker.hunger=worker.thirst=0;worker.fatigue=0;
        for(auto& stock:state->world.tiles){stock.wood=0;stock.stone=0;}
        state->world.tiles[tile].wood=4;state->world.tiles[tile].stone=4;
        if(haul){
            state->world.tiles[destination].wood=6;state->world.tiles[destination].stone=2;
            state->wild.tiles[destination].forage_stock=0;
            state->world.tiles[tile].food=state->world.tiles[destination].food=200;
            state->world.tiles[tile].water=state->world.tiles[destination].water=200;
        }
        state->wild.tiles[tile].forage_stock=0; // isolate competing cordage demand in this fixture
        auto* holder=discovery::insert_holder(state->knowledge,worker.id);
        check(holder&&discovery::ensure_community(state->world,state->knowledge,*holder,worker),"known worker community");
        holder=&state->knowledge.holders[discovery::holder_index(state->knowledge,worker.id)];
        holder->known=discovery::tech_bit(discovery::stone_tools)|discovery::tech_bit(discovery::ore_recognition)|discovery::tech_bit(discovery::mining);
        for(auto tech:{discovery::stone_tools,discovery::ore_recognition,discovery::cordage,discovery::hafting,discovery::mining}){
            auto* annual=discovery::reserve_annual(state->knowledge,holder->community,tech);
            check(annual!=nullptr,"reserve retained fixture knowledge");annual->level=annual->historical_max=1;
        }
        const auto kind=state->minerals.deposits[tile].kind;const auto amount=state->minerals.deposits[tile].remaining;
        const auto accepted=state->world.seed;
        // Explicit proof of qualification and no premature result, on
        // the same real retained-knowledge owner as the actual scheduler.
        {
            prospecting::Scope scope(1);work_accident::Capture capture;
            check(prospecting::eligible(state->world,state->minerals,state->knowledge,state->sites,worker,&state->garden.sanctuary),"qualified offer missing");
            auto old=holder->known;holder->known=discovery::tech_bit(discovery::stone_tools);
            check(!prospecting::eligible(state->world,state->minerals,state->knowledge,state->sites,worker,&state->garden.sanctuary),"unlearned worker admitted");
            holder->known=old;
        }
        sim=std::make_unique<integrated::Simulation>();check(sim->restore(*state,{}),"controlled retained tech origin rejected");state.reset();
        archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
        auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
                    sim->state().world.next_citizen_id,archive::profile_identity());
        disk.save(sim->state(),history,true);
        run::immutable_text(root/"run.meta",run::run_meta(seed,accepted,cadence));
        for(std::uint64_t end:haul?std::vector<std::uint64_t>{3,9,20,33,65}:std::vector<std::uint64_t>{3,9,20}){
            auto loaded=disk.load(seed,cadence);
            sim=std::make_unique<integrated::Simulation>();check(archive::install(*sim,*loaded.snapshot,loaded.history),"install committed origin");
            auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
            const auto start=sim->state().world.tick;loaded.snapshot.reset();
            const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
            fs::create_directory(folder);
            full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
            auto result=full::run_segment(*sim,loaded.history,lineage,seed,cadence,end,end,22,folder,lifetime);
            check(result.end_tick==end,"controlled survey progression");
            run::immutable_text(folder/"segment.meta",run::segment_meta(seed,accepted,cadence,start,end,result.peak,result.status,folder));
            disk.save(sim->state(),loaded.history);
            const auto& d=sim->state().minerals.deposits[tile];
            const auto* actor=live_citizen(sim->state().world,3);
            if(!actor)throw std::runtime_error("controlled surveyor died");
            check(d.kind==kind&&d.remaining+d.ore_bin+d.stored_ore==amount,"mine created or lost geological stock");
            check(d.survey_progress==3&&d.discovered,"actual scheduler did not progress survey");
            check(actor->career_time.ticks[career::work_time::index(11)]>=3,"prospector paid ticks missing");
            if(end==3)check(!d.mine_progress&&!d.ore_bin,"mine started before completed survey");
            if(end==9)check(d.mine_progress>0&&!d.ore_bin,"mine not preparing before restart");
            if(end==20&&!haul){
                check(d.mine_progress==9&&d.ore_bin>0&&d.mine_tool+d.ore_bin==8,"actual site did not extract conserved ore");
                check(actor->career_time.ticks[career::work_time::index(12)]>=11,"miner paid ticks missing");
            }
            if(haul&&end==65){
                check(d.store_tile==destination+1&&d.store_progress==7&&d.stored_ore>0,
                      "unified scheduler did not actually build and deliver ore");
                check(d.stored_ore+d.ore_bin==d.mined_total,"physical mine/stockpile balance");
                std::cout<<"manual ore units="<<unsigned(d.stored_ore)<<" source="<<tile<<" destination="<<destination<<'\n';
            }

        }
        // Full local bin, inaccessible deposits and missing tools/materials
        // must never grant additional stock or paid work.
        terrain_resources::Deposit full_bin{20,terrain_resources::Mineral::iron,1,3,32,9,32,0};
        std::uint8_t bin=5,store=48;check(!ore_logistics::manual_transfer(bin,store)&&bin==5&&store==48,"full stockpile accepted cargo");
        terrain_resources::Deposit candidate{}; Tile next{};
        Tile resources{};resources.wood=10;resources.stone=10;
        check(prospecting::plan_mine(full_bin,resources,candidate,next)==mining::Result::denied,
              "full mine bin still produced ore");
        auto& live=sim->state();
        auto trial=std::make_unique<integrated::State>(live);
        {
            genesis::lab::EcologyEvidence ecology((root/"cordage-regression").string());
            ecology.sample(*trial);
            unsigned available=0;
            while(available<trial->wild.tiles.size()&&!trial->wild.tiles[available].forage_stock)++available;
            check(available<trial->wild.tiles.size(),"no test biomass");
            check(cordage::make(trial->wild.raw_hides.bindings,available,trial->wild.tiles[available].forage_stock),
                  "actual biomass conversion failed");
            ++trial->world.tick;
            ecology.sample(*trial); // earlier code rejected this valid physical conversion
        }
        // Ordinary ore recognition cannot reveal specialized future
        // resource families just because the planet already contains them.
        terrain_resources::Deposit hidden{12,terrain_resources::Mineral::petroleum,0,0};
        unsigned progress=0;
        for(unsigned i=0;i<3;++i)check(terrain_resources::survey_step(hidden,progress,
            terrain_resources::basic_survey_kind(hidden.kind)),"basic survey work denied");
        check(!hidden.discovered&&progress==3&&hidden.remaining==12,"advanced resource leaked early");
        std::cout<<"PASS actual unified mining, finite stock, tool wear, paid labor and restart\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
