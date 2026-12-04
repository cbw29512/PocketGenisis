#include "../tools/lab_full_profile.hpp"
#include "../tools/lab_full_archive_retirement.hpp"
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
static std::unique_ptr<integrated::State> death_fixture(std::uint64_t seed,
                                                        std::uint64_t cadence,
                                                        std::size_t deaths) {
    auto source=std::make_unique<integrated::Simulation>();
    check(source->create(seed)&&source->configure_cadence(cadence),
          "retirement fixture founding or cadence failed");
    auto state=std::make_unique<integrated::State>(source->state());
    auto& world=state->world;
    for(std::uint64_t year=1;year<=18;++year) {
        world.tick=(year-1)*ticks_per_year+1;
        exceptional::Event event{};
        check(exceptional::advance(world,state->falls,event),"annual event scheduling failed");
        world.tick=state->falls.scheduled.tick;
        check(exceptional::advance(world,state->falls,event),"annual event execution failed");
    }
    world.tick=18*ticks_per_year+1;
    exceptional::Event current{};
    check(exceptional::advance(world,state->falls,current),"year-19 event scheduling failed");
    check(exceptional::valid(state->falls,world.tick),"year-19 event state invalid");
    world.descendant_count=0;
    world.archive_count=deaths;
    world.next_citizen_id=3+deaths;
    // This is a synthetic capacity fixture, not a demographic simulation.
    // Founder-born minors cannot die in the sanctuary; use adult deaths
    // on a reachable land tile outside it and retain the real validators.
    const auto& sanctuary=state->garden.sanctuary;
    int exit_x=-1,exit_y=-1;
    for(unsigned d=0;d<4;++d) {
        const int x=int(sanctuary.x)+garden::exit_dx[d];
        const int y=int(sanctuary.y)+garden::exit_dy[d];
        if(land_walkable(world,x,y)){exit_x=x;exit_y=y;break;}
    }
    check(exit_x>=0&&exit_y>=0,"retirement fixture has no legal Garden exit");
    for(std::size_t i=0;i<deaths;++i) {
        Citizen citizen{};
        citizen.id=3+i;citizen.parent1=1;citizen.parent2=2;
        citizen.birth_tick=1;
        citizen.x=static_cast<std::uint16_t>(exit_x);
        citizen.y=static_cast<std::uint16_t>(exit_y);
        citizen.health=0;citizen.thirst=100;citizen.lifespan_years=70;
        citizen.action=Action::idle;citizen.birth_outcome=BirthOutcome::normal;
        // Exercise both the first segment and the final partial retirement.
        if(i==0||i==903) {
            citizen.carried={world.tick+1,1,1};
            ++world.supplies.gathered_food;++world.supplies.gathered_water;
        }
        world.archive[i]={citizen,world.tick,DeathCause::dehydration};
    }
    state->knowledge.seen_archive=static_cast<std::uint32_t>(deaths);
    check(garden::complete_integrated_tick(world,state->garden),
          "Garden could not reconcile resident death history");
    check(valid_population(world),"synthetic resident population validation failed");
    check(garden::valid_for_world(world,state->garden),"synthetic Garden validation failed");
    check(discovery::records_valid(world,state->knowledge),"synthetic research archive validation failed");
    check(discovery::founder_archive_valid(state->knowledge),"synthetic founder archive validation failed");
    check(exceptional::valid(state->falls,world.tick),"synthetic annual-event validation failed");
    check(integrated::valid(*state),"synthetic resident death history is invalid");
    return state;
}

int main() {
    try {
        constexpr std::uint64_t seed=73,cadence=60;
        Directory directory;
        archive::HostArchiveCheckpoint disk(directory.path);
        auto state=death_fixture(seed,cadence,5000);
        auto index=history::DiskIndex::load(directory.path,state->world.seed,0,
            state->world.next_citizen_id,archive::profile_identity());
        auto lineage=storage::ReplayLineage::build(state->world,index);
        check(lineage.valid(state->world)&&lineage.validate_full(state->world),
              "initial replay lineage validation failed");
        auto invalid_world=state->world;++invalid_world.next_citizen_id;
        check(!lineage.valid(invalid_world),"constant-time lineage check missed identity drift");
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
        std::cout<<"PASS crash-safe external history retirement, partial batches and previous recovery\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<"FAIL full archive retirement: "<<error.what()<<'\n';
        return 1;
    }
}
