// Actual unified material producers must stop converting input at local
// surplus, releasing labor to other already-wired opportunities.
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
        if(argc!=2)throw std::runtime_error("requires empty evidence directory");
        const fs::path root=argv[1];check(fs::is_directory(root)&&fs::is_empty(root),"fixture directory");
        fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
        constexpr std::uint64_t seed=47,cadence=43200;
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"create world");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& w=state->world;auto& worker=w.descendants[0];
        unsigned tile=width*height,neighbor=width*height;
        for(unsigned i=0;i<w.tiles.size();++i){
            if(w.tiles[i].surface!=Surface::land||!state->wild.tiles[i].count[wildlife::deer]||
               !state->wild.tiles[i].forage_stock||state->wild.developed[i]||
               !terrain_resources::basic_survey_kind(state->minerals.deposits[i].kind)||
               founder_policy::contains(state->garden.sanctuary,i%width,i/width))continue;
            bool isolated=true;
            for(unsigned k=1;k<w.descendant_count;++k){
                const auto& c=w.descendants[k];
                if(std::abs(int(c.x)-int(i%width))+std::abs(int(c.y)-int(i/width))<10)isolated=false;
            }
            if(!isolated||i%width+1>=unsigned(width)||w.tiles[i+1].surface!=Surface::land||
               founder_policy::contains(state->garden.sanctuary,(i+1)%width,(i+1)/width))continue;
            tile=i;neighbor=i+1;break;
        }
        check(tile<width*height,"no controlled physical work site");
        worker.x=tile%width;worker.y=tile/width;worker.hunger=worker.thirst=0;worker.fatigue=0;
        for(auto& stock:w.tiles){stock.wood=0;stock.stone=0;}
        w.tiles[tile].stone=5;w.tiles[tile].water=20;w.tiles[tile].food=100;
        // Material source is a real animal removal in the controlled
        // initial state, not a fabricated raw stock or historical record.
        harvest::Receipt harvest{};
        check(wildlife::take_meat(state->wild.tiles[tile],state->ecology,true,&harvest)&&
              harvest.species==wildlife::deer,"actual initial harvest");
        hides::record(state->wild.raw_hides,tile,harvest.species,0);
        auto* holder=discovery::insert_holder(state->knowledge,worker.id);
        check(holder&&discovery::ensure_community(w,state->knowledge,*holder,worker),"community");
        holder=&state->knowledge.holders[discovery::holder_index(state->knowledge,worker.id)];
        for(auto tech:{discovery::stone_tools,discovery::ore_recognition,discovery::hide_processing,discovery::cordage}){
            holder->known=holder->known|discovery::tech_bit(tech);
            auto* annual=discovery::reserve_annual(state->knowledge,holder->community,tech);
            check(annual!=nullptr,"retained fixture knowledge");annual->level=annual->historical_max=1;
        }
        const auto accepted=w.seed;
        sim=std::make_unique<integrated::Simulation>();check(sim->restore(*state,{}),"restore controlled state");state.reset();
        archive::HostArchiveCheckpoint disk((root/"checkpoint").string());
        auto history=storage::lab_full_history::DiskIndex::load((root/"checkpoint").string(),accepted,0,
                    sim->state().world.next_citizen_id,archive::profile_identity());
        disk.save(sim->state(),history,true);
        run::immutable_text(root/"run.meta",run::run_meta(seed,accepted,cadence));
        for(std::uint64_t end:{2,5}){
            auto loaded=disk.load(seed,cadence);
            sim=std::make_unique<integrated::Simulation>();
            check(archive::install(*sim,*loaded.snapshot,loaded.history),"install committed world");
            auto lineage=storage::ReplayLineage::build_verified(sim->state().world,loaded.history);
            const auto start=sim->state().world.tick;loaded.snapshot.reset();
            const auto folder=root/"segments"/(std::to_string(start)+"-"+std::to_string(end)+".segment");
            fs::create_directory(folder);
            full::LifetimeEvidence lifetime(sim->state().world,loaded.history,root.string());
            auto result=full::run_segment(*sim,loaded.history,lineage,seed,cadence,end,end,22,folder,lifetime);
            check(result.end_tick==end,"controlled scheduler stopped");
            run::immutable_text(folder/"segment.meta",run::segment_meta(seed,accepted,cadence,start,end,result.peak,result.status,folder));
            disk.save(sim->state(),loaded.history);
        }
        const auto& final=sim->state();const auto& stock=final.wild.raw_hides;
        const auto* actor=live_citizen(final.world,3);
        check(actor&&stock.converted==1&&stock.bindings.produced==1&&hides::balance(stock)==1,
              "surplus conversion did not stop at real local resident reserve");
        check(final.minerals.deposits[tile].survey_progress==3&&
            actor->career_time.ticks[career::work_time::index(10)]==2&&
            actor->career_time.ticks[career::work_time::index(11)]==3,
            "material supply competed with and released paid work to actual prospecting");
        // Real local stock and actual residents are sufficient inputs to
        // the same shortage owner. A full neighborhood suppresses work on
        // the adjacent tile as well; a second actual resident raises demand.
        auto next=std::make_unique<integrated::State>(final);
        auto& c=next->world.descendants[live_slot(next->world,3)-2];
        material_demand::Index full_demand{};
        full_demand.build(next->world,&next->garden.sanctuary);
        check(!material_demand::hides_at(next->wild.raw_hides,full_demand,c,tile).pressure()&&
              !material_demand::cordage_at(next->wild.raw_hides,full_demand,c,neighbor).pressure(),
              "adjacent existing stock does not create duplicate demand");
        auto& arrival=next->world.descendants[1];
        arrival.x=neighbor%width;arrival.y=neighbor/width;
        material_demand::Index additional{};
        additional.build(next->world,&next->garden.sanctuary);
        const auto h=material_demand::hides_at(next->wild.raw_hides,additional,c,tile);
        const auto b=material_demand::cordage_at(next->wild.raw_hides,additional,c,tile);
        check(h.required==2&&h.supplied==1&&h.pressure()==5000&&b.pressure()==5000,
              "actual population shortage did not reopen both producer opportunities");
        check(final.wild.tiles[tile].forage_stock>0,"fixture ran out of biomass instead of pausing at surplus");
        std::cout<<"PASS actual paid hide and binding demand, survey competition, adjacent stock, new arrival and restart\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
