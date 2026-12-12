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
        if(argc!=2)throw std::runtime_error("requires empty controlled evidence directory");
        const fs::path root=argv[1];check(fs::is_directory(root)&&fs::is_empty(root),"fixture directory");
        fs::create_directory(root/"checkpoint");fs::create_directory(root/"segments");
        constexpr std::uint64_t seed=47,cadence=43200;
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"create actual planet");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& worker=state->world.descendants[0];
        unsigned tile=width*height;
        // Only the fixture chooses a known hidden target; the runtime's
        // offer does not read the geological kind before actual completion.
        for(unsigned i=0;i<state->minerals.deposits.size();++i){
            const auto& d=state->minerals.deposits[i];
            if(terrain_resources::basic_survey_kind(d.kind)&&state->world.tiles[i].surface==Surface::land&&
               !founder_policy::contains(state->garden.sanctuary,i%width,i/width)) {tile=i;break;}
        }
        check(tile<width*height,"no fixture deposit");
        worker.x=tile%width;worker.y=tile/width;worker.hunger=worker.thirst=0;worker.fatigue=0;
        for(auto& stock:state->world.tiles){stock.wood=0;stock.stone=0;}
        auto* holder=discovery::insert_holder(state->knowledge,worker.id);
        check(holder&&discovery::ensure_community(state->world,state->knowledge,*holder,worker),"known worker community");
        holder=&state->knowledge.holders[discovery::holder_index(state->knowledge,worker.id)];
        holder->known=discovery::tech_bit(discovery::stone_tools)|discovery::tech_bit(discovery::ore_recognition);
        for(auto tech:{discovery::stone_tools,discovery::ore_recognition}){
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
        for(std::uint64_t end:{1,3}){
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
            check(d.kind==kind&&d.remaining==amount,"prospecting invented or extracted stock");
            check(d.survey_progress==end&&bool(d.discovered)==(end==3),"actual scheduler did not progress survey");
            check(actor->career_time.ticks[career::work_time::index(11)]==end,"prospector paid ticks missing");
            if(end==3){prospecting::Scope scope(4);work_accident::Capture capture;
                Citizen next=*actor;next.action=Action::idle;next.hunger=next.thirst=0;
                check(!prospecting::eligible(sim->state().world,sim->state().minerals,sim->state().knowledge,
                    sim->state().sites,next,&sim->state().garden.sanctuary),"surveyed tile offered again");}

        }
        // Ordinary ore recognition cannot reveal specialized future
        // resource families just because the planet already contains them.
        terrain_resources::Deposit hidden{12,terrain_resources::Mineral::petroleum,0,0};
        unsigned progress=0;
        for(unsigned i=0;i<3;++i)check(terrain_resources::survey_step(hidden,progress,
            terrain_resources::basic_survey_kind(hidden.kind)),"basic survey work denied");
        check(!hidden.discovered&&progress==3&&hidden.remaining==12,"advanced resource leaked early");
        std::cout<<"PASS actual unified paid survey, hidden kind, resume and career credit\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
