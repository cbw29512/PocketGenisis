#pragma once
#include "lab_evidence_file.hpp"
#include "lab_full_profile.hpp"
#include "lab_full_run_storage.hpp"
#include "lab_full_food_watch.hpp"
#include "lab_segment_timing.hpp"
#include "lab_full_statistics.hpp"
#include "lab_evidence.hpp"
#include "lab_full_lifetime_evidence.hpp"
#include "lab_full_archive_pressure.hpp"
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
#include "lab_material_evidence.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "lab_manure_work_evidence.hpp"
#include "lab_pollution_evidence.hpp"
#include "lab_cordage_evidence.hpp"
#include "lab_clothing_evidence.hpp"
#include "lab_material_handoff_evidence.hpp"
#include "lab_career_support_evidence.hpp"
#include "lab_guardianship_evidence.hpp"
#include "lab_residence_evidence.hpp"
#endif
#endif
#include "../storage/lab_full_history_index.hpp"
#include "../storage/replay_lineage.hpp"
#include <fstream>
#include <filesystem>
#include <sstream>
#include <string>
#include <chrono>
#include <sys/resource.h>

namespace genesis::lab::full_engine {
struct SegmentResult {std::uint64_t end_tick{},peak{};std::string status;};
inline long peak_rss_kb() {
    rusage usage{};
    return getrusage(RUSAGE_SELF,&usage)==0?usage.ru_maxrss:-1;
}
template<class HistoryIndex> inline SegmentResult run_segment(integrated::Simulation& sim,
        const HistoryIndex& history,
        const storage::ReplayLineage& lineage,std::uint64_t requested_seed,
        std::uint64_t cadence,std::uint64_t segment_end,std::uint64_t experiment_target,
        std::uint64_t peak,const std::filesystem::path& directory,LifetimeEvidence& lifetime) {
    const auto prefix=(directory/("seed-"+std::to_string(requested_seed))).string();
    Evidence evidence(prefix,sim.state(),"natural",&lifetime.names,&lifetime.completed);
    EvidenceFile csv(prefix+".years.csv"),json(prefix+".years.json"),research(prefix+".research.csv");
    for(auto* out:{&csv,&json,&research})out->exceptions(std::ios::badbit|std::ios::failbit);
    write_csv_header(csv);write_research_header(research);
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
    EvidenceFile material_csv(prefix+".materials.csv");
    material_csv.exceptions(std::ios::badbit|std::ios::failbit);
    materials::header(material_csv);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    materials::ProcessingEvidence material_work(prefix,sim.state().wild.raw_hides,sim.state().world.tick);
    ManureWorkEvidence manure_work(prefix);
    PollutionEvidence pollution_evidence(prefix,sim.state().animals.organic.pollution);
    CordageEvidence cordage_work(prefix,sim.state().wild.raw_hides.bindings);
    ClothingEvidence clothing_work(prefix,sim.state().wild.raw_hides);
    MaterialHandoffEvidence material_handoffs(prefix);
    CareerSupportEvidence career_supports(prefix);
    GuardianshipEvidence guardianship(prefix);
    ResidenceEvidence residence(prefix);
#endif
#endif
    std::ostringstream catalog,gaps;write_event_catalog(catalog);write_accounting_gaps(gaps);
#ifdef PG_LAB_FAT_EVIDENCE_EXPERIMENT
    run_storage::fat_immutable_text(directory/"event_catalog.csv",catalog.str());
    run_storage::fat_immutable_text(directory/"accounting_gaps.csv",gaps.str());
#else
    run_storage::immutable_text(directory/"event_catalog.csv",catalog.str());
    run_storage::immutable_text(directory/"accounting_gaps.csv",gaps.str());
#endif
    const HistorySummary history_summary{history.count(),history.causes()};
    bool first=true;std::array<FoodWatch,construction::store_count> food{};
    const auto food_total=[&](std::uint64_t FoodWatch::*field){
        std::uint64_t n=0;for(const auto& watch:food)n+=watch.*field;return n;
    };
    std::uint64_t active_max=0,active_sum=0;
    const auto began=std::chrono::steady_clock::now();auto year_began=began;
    std::uint64_t elapsed=0;
    auto emit=[&](const char* status) {
        const auto& state=sim.state();const auto year=state.world.tick/ticks_per_year;
        peak=std::max(peak,state.world.descendant_count+2);
        const auto row=capture(state,requested_seed,year,peak,cadence,status,active_max,active_sum,
            food_total(&FoodWatch::fresh_deposited),food_total(&FoodWatch::dried_completed),food_total(&FoodWatch::fresh_spoiled),food_total(&FoodWatch::dried_spoiled),
            &history_summary);
        write_csv_row(csv,row);if(!first)json<<',';first=false;write_json_row(json,row);
        write_research_rows(research,state,year);csv.flush();json.flush();research.flush();
#ifdef PG_LAB_RAW_HIDE_EXPERIMENT
        materials::snapshot(material_csv,state.wild.raw_hides,state.world.tick);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        cordage_work.snapshot(state.wild.raw_hides.bindings,state.world.tick);
        material_handoffs.snapshot(state.wild.raw_hides,state.world.tick);
        clothing_work.snapshot(state.wild.raw_hides,state.world.tick);
#endif
        material_csv.flush();
#endif
        std::cerr<<"seed="<<requested_seed<<" accepted="<<row.accepted_seed<<" year="<<row.year
                 <<" tick="<<row.tick<<" status="<<row.status<<" living="<<row.living
                 <<" births="<<row.births<<" deaths="<<row.deaths<<" discoveries="<<row.discoveries
                 <<" research_attempts="<<row.research_attempts<<" research_successes="<<row.research_successes
                 <<" annual_attempts="<<row.annual_attempts<<" annual_advances="<<row.annual_advances
                 <<" configured_ppm="<<row.configured_ppm<<" admission_attempts="<<row.admission_attempts
                 <<" elapsed_ms="<<elapsed<<" peak_rss_kb="<<peak_rss_kb()<<'\n';
    };
    if(!lineage.validate_full(sim.state().world))
        throw std::runtime_error("invalid full-engine segment origin lineage");
    // Closed engine loop: birth identities are monotonic; all untrusted
    // origins and committed boundaries still receive the strict audit.
    const auto trusted_tick=[&](const World& world) noexcept {
        return lineage.trusted_tick_counts(world);
    };
    json<<'[';emit("start");
    std::string status="checkpoint";
    SegmentTiming timing;
    phase_profile::Timing phases;
    while(sim.state().world.tick<segment_end) {
        std::array<storage::batches::Ledger,construction::store_count> lots_before{};
        std::array<std::uint64_t,construction::store_count> drying_before{};
        for(unsigned i=0;i<construction::store_count;++i){
            const auto& stock=storage::local_state(sim.state().reserve,i);
            lots_before[i]=stock.lots;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            drying_before[i]=stock.drying_expiry;
#endif
        }
        timing.begin();
        phases.begin();
        if(!sim.step_with_population(cadence,trusted_tick))
            throw std::runtime_error("external-history simulation step failed at "+
                                     std::to_string(sim.state().world.tick));
        phases.finish();
        timing.engine();
        evidence.step(sim);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        material_work.drain(sim.state().wild.raw_hides,sim.state().world.tick);
        manure_work.drain(sim.state().world.tick);
        pollution_evidence.drain(sim.state().world.tick);
        cordage_work.drain(sim.state().wild.raw_hides.bindings,sim.state().world.tick);
        clothing_work.drain(sim.state().wild.raw_hides,sim.state().world.tick,&sim.state().military_equipment);
        material_handoffs.drain(sim.state().world.tick);
        career_supports.drain(sim.state().world.tick);
        guardianship.drain();
        residence.drain();
#endif
        timing.evidence();const auto& state=sim.state();
        for(unsigned i=0;i<construction::store_count;++i)
            food[i].account(lots_before[i],storage::local_state(state.reserve,i).lots,state.world.tick,drying_before[i]);
        const auto active=discovery::active_experiments(state.knowledge);
        active_sum+=active;active_max=std::max<std::uint64_t>(active_max,active);
        peak=std::max(peak,state.world.descendant_count+2);
        const auto headroom=admission_headroom(state.world);
        if(!headroom.valid)throw std::runtime_error("invalid capacity accounting");
        // A full resident tail can be retired at the year boundary. Only an
        // exhausted active population or an empty, non-retireable history
        // ledger is a genuine capacity stop.
        const bool capped=!headroom.active_remaining||
            (!headroom.history_remaining&&!state.world.archive_count);
        const bool at_segment_end=state.world.tick==segment_end;
        const bool at_experiment_target=state.world.tick==experiment_target;
        const bool archive_boundary=needs_genesis_archive_boundary(state.world,headroom);
        timing.accounting();
        if(!capped&&!at_segment_end&&!archive_boundary)continue;
        if(!integrated::valid_with_population(state,lineage))
            throw std::runtime_error("external-history segment boundary invariant failed");
        elapsed=static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now()-year_began).count());
        evidence.snapshot(state);
        status=at_experiment_target?"complete":capped?"capacity_stop":
               at_segment_end?"year":"archive_boundary";
        emit(status.c_str());break;
    }
    json<<"]\n";json.flush();csv.flush();research.flush();
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    material_work.flush();manure_work.flush();pollution_evidence.flush();cordage_work.flush();clothing_work.flush();material_handoffs.flush();career_supports.flush();guardianship.flush();residence.flush();
#endif
    timing.report(std::cerr,requested_seed,sim.state().world.tick);
    phases.report(std::cerr,requested_seed,sim.state().world.tick);
    return {sim.state().world.tick,peak,status};
}
}
