#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
#include "../tools/lab_full_statistics_population.hpp"
#include "../tools/lab_full_lifetime_evidence.hpp"
#include <sstream>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

using namespace genesis;
namespace archive=storage::lab_full_archive_checkpoint;
namespace history=storage::lab_full_history;
namespace full_engine=::genesis::lab::full_engine;

static void check(bool ok,const char* message) {
    if(!ok)throw std::runtime_error(message);
}
struct Directory {
    std::string path="/tmp/pg-full-retirement-XXXXXX";
    Directory(){if(!::mkdtemp(path.data()))throw std::runtime_error("mkdtemp failed");}
    ~Directory(){std::error_code error;std::filesystem::remove_all(path,error);}
};
#include "lab_full_archive_retirement_fixture.hpp"

int main() {
    try {
        constexpr std::uint64_t seed=73,cadence=60;
        Directory directory;
        archive::HostArchiveCheckpoint disk(directory.path);
        auto state=death_fixture(seed,cadence,5000);
        auto index=history::DiskIndex::load(directory.path,state->world.seed,0,
            state->world.next_citizen_id,archive::profile_identity());
        // Synthetic first discovery at the adult's final observed tick.
        // Preserve its original attribution even after the discoverer retires.
        auto& first_discovery=state->knowledge.first[discovery::fire];
        first_discovery={state->world.tick,3};
        state->knowledge.founder_archive=discovery::tech_bit(discovery::fire);
        ++state->knowledge.attempts;++state->knowledge.successes;
        check(archive::valid_discovery_provenance(*state,index),
              "resident adult discovery provenance rejected");
        first_discovery.tick=1;
        check(!archive::valid_discovery_provenance(*state,index),
              "infant discovery provenance accepted");
        first_discovery.tick=state->world.tick;
        auto lineage=storage::ReplayLineage::build(state->world,index);
        check(lineage.valid(state->world)&&lineage.validate_full(state->world),
              "initial replay lineage validation failed");
        auto invalid_world=state->world;++invalid_world.next_citizen_id;
        check(!lineage.valid(invalid_world),"constant-time lineage check missed identity drift");
        full_engine::LifetimeEvidence before_evidence(state->world,index);
        std::ostringstream before_hall;
        lab::hall::snapshot(before_hall,state->world,state->knowledge,before_evidence.names,
                            before_evidence.completed);
        disk.save(*state,index,true);

        // Simulate a crash after immutable segment publication but before the
        // checkpoint/index retirement transaction commits.
        auto first=full_engine::oldest_history_segment(*state,index);
        disk.publish_history_segment(first);
        auto loaded=disk.load(seed,cadence);
        check(loaded.pending&&loaded.pending->records.size()==64&&
              loaded.snapshot->history.count==0,"published retirement was not recovered as pending");
        auto sim=std::make_unique<integrated::Simulation>();
        check(archive::install(*sim,*loaded.snapshot,loaded.history),
              "pending retirement checkpoint restore failed");
        auto resumed_index=std::move(loaded.history);
        auto resumed_lineage=storage::ReplayLineage::build_verified(sim->state().world,resumed_index);
        // A structurally valid segment with modified Citizen data must not
        // alter the resident tail or the external index before it is rejected.
        auto mismatched=*loaded.pending;
        mismatched.records.front().citizen.lifespan_years=71;
        check(history::valid_segment(mismatched),"altered retirement fixture must remain structurally valid");
        const auto prior_fingerprint=resumed_index.fingerprint();
        bool mismatch_rejected=false;
        try {
            full_engine::finish_pending_retirement(sim,resumed_index,resumed_lineage,disk,mismatched);
        } catch(const std::runtime_error& error) {
            mismatch_rejected=std::string(error.what())==
                "full-engine retirement differs from resident death prefix";
        }
        check(mismatch_rejected&&resumed_index.count()==0&&
              resumed_index.fingerprint()==prior_fingerprint&&sim->state().world.archive_count==5000&&
              resumed_lineage.validate_full(sim->state().world),
              "mismatched retirement must fail before altering history or lineage");
        full_engine::finish_pending_retirement(sim,resumed_index,resumed_lineage,disk,*loaded.pending);
        check(resumed_lineage.validate_full(sim->state().world),
              "replayed pending retirement failed full resident audit");
        check(resumed_index.dead_food()==1&&resumed_index.dead_water()==1&&
              portable::valid_ledger(sim->state().world),"first retirement lost carried supplies");
        full_engine::retire_completed_year(sim,resumed_index,resumed_lineage,disk);
        check(resumed_index.count()==904&&sim->state().world.archive_count==4096,
              "bounded retirement did not preserve the expected resident tail");

        auto current=disk.load(seed,cadence);
        check(current.snapshot->history.count==904&&
              current.snapshot->state->world.archive_count==4096&&!current.pending,
              "latest retirement checkpoint failed to reload");
        check(current.history.dead_food()==2&&current.history.dead_water()==2&&
              portable::valid_ledger(current.snapshot->state->world),"reloaded archive lost supplies");
        // A locally balanced but forged derived cache must still be rejected.
        auto& supplies=current.snapshot->state->world.supplies;
        ++supplies.external_dead_food;++supplies.gathered_food;
        check(portable::valid_ledger(current.snapshot->state->world)&&
              !archive::valid(*current.snapshot,current.history),"forged archive supply cache accepted");
        auto previous=disk.load_previous(seed,cadence);
        check(previous.snapshot->history.count==896&&previous.pending&&
              previous.pending->records.size()==8,
              "previous checkpoint did not expose the final partial retirement");
        auto recovery=std::make_unique<integrated::Simulation>();
        check(archive::install(*recovery,*previous.snapshot,previous.history),
              "previous retirement checkpoint restore failed");
        auto previous_index=std::move(previous.history);
        auto previous_lineage=storage::ReplayLineage::build_verified(recovery->state().world,previous_index);
        full_engine::finish_pending_retirement(recovery,previous_index,previous_lineage,disk,*previous.pending);
        auto verified=disk.load(seed,cadence);
        check(verified.snapshot->history.count==904&&
              verified.snapshot->state->world.archive_count==4096&&
              verified.history.dead_food()==2&&verified.history.dead_water()==2&&
              portable::valid_ledger(verified.snapshot->state->world),
              "explicit previous-state replay did not reproduce the committed retirement");
        check(verified.snapshot->state->knowledge.first[discovery::fire].founder==3&&
              verified.snapshot->state->knowledge.first[discovery::fire].tick==state->world.tick&&
              archive::valid_discovery_provenance(*verified.snapshot->state,verified.history),
              "permanent discovery provenance lost after retirement and recovery");
        auto& restored_first=verified.snapshot->state->knowledge.first[discovery::fire];
        restored_first.tick=1;
        check(!archive::valid(*verified.snapshot,verified.history),
              "archived infant discovery passed checkpoint validation");
        restored_first.tick=state->world.tick;
        // Retired original discoverer and longevity leader must retain their
        // names and historical records in a new process and yearly segment.
        full_engine::LifetimeEvidence after_evidence(verified.snapshot->state->world,verified.history);
        std::ostringstream after_hall;
        lab::hall::snapshot(after_hall,verified.snapshot->state->world,verified.snapshot->state->knowledge,
                            after_evidence.names,after_evidence.completed);
        check(before_evidence.names.display(3)==after_evidence.names.display(3)&&
              before_evidence.names.display(5002)==after_evidence.names.display(5002)&&
              before_hall.str()==after_hall.str()&&after_evidence.completed.id==3,
              "retirement changed permanent identity or Hall history");
        full_engine::YearRow before_row{},after_row{};
        full_engine::capture_population(*state,before_row);
        const full_engine::HistorySummary summary{verified.history.count(),verified.history.causes()};
        full_engine::capture_population(*verified.snapshot->state,after_row,&summary);
        check(before_row.births==after_row.births&&after_row.births==5000&&
              before_row.deaths==after_row.deaths&&after_row.deaths==5000&&
              before_row.living==after_row.living&&after_row.living==2&&
              before_row.dehydration==after_row.dehydration,
              "archive retirement changed lifetime population statistics");
        bool missing_summary_rejected=false;
        try {
            full_engine::YearRow invalid{};
            full_engine::capture_population(*verified.snapshot->state,invalid);
        } catch(const std::runtime_error& error) {
            missing_summary_rejected=std::string(error.what())=="lifetime population accounting mismatch";
        }
        check(missing_summary_rejected,"statistics accepted missing external history");
        std::cout<<"PASS crash-safe external history retirement, partial batches and previous recovery\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL full archive retirement: "<<error.what()<<'\n';
        return 1;
    }
}
