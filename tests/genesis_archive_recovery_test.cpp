#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include "../tools/lab_full_archive_pressure.hpp"
#include "../tools/lab_full_lifetime_evidence.hpp"
#include "../tools/lab_full_statistics_population.hpp"
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace genesis;
namespace cp=storage::lab_full_archive_checkpoint;
namespace hist=storage::lab_full_history;
namespace engine=lab::full_engine;
static void check(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Scratch {
    std::string path="/tmp/pg-genesis-retirement-XXXXXX";
    Scratch(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Scratch(){std::error_code error;std::filesystem::remove_all(path,error);}
};
// Controlled extinction fixture, not a natural mortality sample. Preserve
// the actual generated identities and use the real recovery transaction.
template<class Validate> static void extinguish(integrated::State& s,const Validate& validate){
    auto& w=s.world;
    for(std::size_t i=0;i<w.descendant_count;++i){
        auto c=w.descendants[i];c.health=0;c.thirst=100;
        w.archive[w.archive_count++]={c,w.tick,DeathCause::dehydration};
        w.descendants[i]={};
    }
    w.descendant_count=0;
    s.knowledge.seen_archive=w.archive_count;
    check(garden::complete_integrated_tick(w,s.garden,validate),"extinction recovery failed");
}
int main(){
    try{
        constexpr std::uint64_t seed=73,cadence=ticks_per_year;
        Scratch scratch;cp::HostArchiveCheckpoint disk(scratch.path);
        auto sim=std::make_unique<integrated::Simulation>();
        check(sim->create(seed)&&sim->configure_cadence(cadence),"founding failed");
        auto state=std::make_unique<integrated::State>(sim->state());
        auto& w=state->world;
        w.tick=1;exceptional::Event event{};
        check(exceptional::advance(w,state->falls,event),"annual scheduling failed");
        extinguish(*state,valid_population);
        check(integrated::valid(*state)&&state->garden.genesis_count==2&&w.archive_count==20,
              "invalid first recovery state");
        auto index=hist::DiskIndex::load(scratch.path,w.seed,0,w.next_citizen_id,cp::profile_identity());
        engine::LifetimeEvidence before(w,index);
        disk.save(*state,index,true);
        auto pending=engine::oldest_history_segment(*state,index);
        disk.publish_history_segment(pending);
        auto loaded=disk.load(seed,cadence);
        check(loaded.pending&&loaded.pending->records.size()==20,"pending first generation not recovered");
        // Restore must use a fresh owner; the originating Simulation is
        // deliberately single-initialization and cannot be overwritten.
        sim=std::make_unique<integrated::Simulation>();
        check(cp::install(*sim,*loaded.snapshot,loaded.history),"checkpoint install failed");
        auto history=std::move(loaded.history);
        auto lineage=storage::ReplayLineage::build_verified(sim->state().world,history);
        engine::finish_pending_retirement(sim,history,lineage,disk,*loaded.pending);
        auto retired=disk.load(seed,cadence);
        check(retired.history.count()==20&&!retired.pending&&
              retired.snapshot->state->world.archive_count==0&&
              retired.snapshot->state->garden.genesis_count==2,"retired generation lost");
        engine::LifetimeEvidence after(retired.snapshot->state->world,retired.history);
        check(before.names.display(3)==after.names.display(3)&&
              before.completed.id==after.completed.id&&before.completed.age==after.completed.age,
              "retirement lost original generation identity");
        // The full previous cohort is now external. Recover once again,
        // using the same trusted closed-boundary validator as the runner.
        auto& next=*retired.snapshot->state;
        ++next.world.tick;
        auto trusted=storage::ReplayLineage::build_verified(next.world,retired.history);
        const auto validate=[&](const World& current) noexcept{return trusted.trusted_tick_counts(current);};
        extinguish(next,validate);
        check(next.garden.genesis_count==3&&next.world.next_citizen_id==63,
              "third branch did not preserve issued IDs");
        disk.save(next,retired.history);
        auto final=disk.load(seed,cadence);
        // Rotation after a new cohort must retain the retired, same-tick
        // predecessor rather than reject it because the ID cursor advanced.
        auto predecessor=disk.load_previous(seed,cadence);
        check(predecessor.snapshot->context.tick==1&&predecessor.history.count()==20&&
              predecessor.snapshot->state->world.next_citizen_id==43&&
              predecessor.snapshot->state->garden.genesis_count==2,
              "previous checkpoint lost the committed retired cohort");
        engine::YearRow row{};
        const engine::HistorySummary summary{final.history.count(),final.history.causes()};
        engine::capture_population(*final.snapshot->state,row,&summary);
        check(row.births==0&&row.created==60&&row.deaths==40&&row.living==22&&
              row.genesis_count==3,"lifetime population accounting failed");
        // A forged but locally plausible receipt cannot survive full encode.
        --final.snapshot->state->garden.genesis_count;
        check(!cp::valid(*final.snapshot,final.history),"public snapshot validator accepted forged receipt");
        auto forged=std::make_unique<integrated::Simulation>();
        check(!cp::install(*forged,*final.snapshot,final.history),"restore accepted forged receipt");
        bool refused=false;
        try{(void)cp::encode(*final.snapshot->state,final.history);}
        catch(const std::runtime_error&){refused=true;}
        check(refused,"forged retired Genesis receipt accepted");
        AdmissionHeadroom room{};room.valid=true;room.history_remaining=20;
        check(!engine::needs_genesis_archive_boundary(next.world,room),"premature storage boundary");
        room.history_remaining=19;
        check(engine::needs_genesis_archive_boundary(next.world,room),"recovery headroom not protected");
        std::cout<<"PASS Genesis retired cohorts, pending recovery, third generation, and storage headroom\n";
        return 0;
    }catch(const std::exception& e){
        std::cerr<<"FAIL Genesis archive recovery: "<<e.what()<<'\n';return 1;
    }
}
