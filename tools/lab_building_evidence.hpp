#pragma once
#include "lab_evidence_file.hpp"
#include "lab_building_identity.hpp"
#include "lab_building_snapshot.hpp"
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace genesis::lab {
class BuildingEvidence {
    EvidenceFile events_,samples_,counts_;
    std::array<std::uint64_t,construction::site_count> last_repair_{};
    void event_row(const integrated::State& s,unsigned slot,std::uint64_t event_tick,
                   const char* event,std::uint64_t builder,std::uint64_t repairer) {
        const auto& site=s.sites.sites[slot];
        const auto kind=construction::kind_at(slot);
        const auto& blueprint=construction::blueprints[kind];
        const auto x=unsigned(site.tile%width),y=unsigned(site.tile/width);
        auto stage=site.stage;
        auto finished=site.finished;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        // A new/resumed project may lose its builder in the late hazard
        // phase. No progress occurs on admission; work and identity are
        // unchanged. Emit the actual earlier stage, not the terminal stage.
        const std::string_view action(event);
        if((action=="started"||action=="resumed")&&site.stage==construction::Stage::abandoned&&site.finished==event_tick){
            stage=construction::Stage::building;finished=0;
        }
#endif
        events_<<event_tick<<','<<event<<','<<site.started<<','<<blueprint.name<<','
               <<slot<<','<<site.tile<<','<<x<<','<<y<<','<<site.started<<','
               <<finished<<',';
        if(builder)events_<<builder;
        events_<<','<<unsigned(site.work)<<','<<blueprint.work<<','
               <<building_stage_name(stage)<<',';
#ifdef PG_SHELTER_CONDITION_PROBE
        if(kind==construction::hut&&infrastructure::matches(s.shelter_conditions[slot],site))
            events_<<s.shelter_conditions[slot].remaining;
#endif
        events_<<',';
        if(repairer)events_<<repairer;
        events_<<'\n';
    }
public:
    BuildingEvidence(const std::string& prefix,const integrated::State& initial):
        events_(prefix+".buildings.csv"),samples_(prefix+".building-samples.csv"),
        counts_(prefix+".building-counts.csv") {
        events_.exceptions(std::ios::badbit|std::ios::failbit);
        samples_.exceptions(std::ios::badbit|std::ios::failbit);
        counts_.exceptions(std::ios::badbit|std::ios::failbit);
        events_<<"tick,event_kind,building_local_id,building_kind,site_slot,tile,x,y,"
                 "started_tick,finished_tick,builder_id,work,required_work,stage,"
                 "condition_percent,repairer_id\n";
        samples_<<"tick,building_local_id,building_kind,site_slot,tile,x,y,started_tick,"
                   "finished_tick,last_work_tick,builder_id,stage,work,required_work,"
                   "condition_percent,last_repair_tick,last_repairer_id,manager_id,"
                   "manager_since,manager_last_near,manager_assignments,manager_vacancies,occupied_beds,bed_capacity"
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
                   ",manager_review_age"
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                   ",tool_remaining,tool_crafted,tool_assisted,polity_store_index,polity_field_index,polity_bed_1,polity_bed_2"
#endif
                   "\n";
        counts_<<"tick,site_count\n";
        if(!valid_building_identities(initial))
            throw std::runtime_error("invalid initial building identity set");
#ifdef PG_BUILDING_UPKEEP_PROBE
        for(unsigned i=0;i<construction::site_count;++i)
            last_repair_[i]=initial.shelter_conditions[i].last_repair;
#endif
    }
    void step(const integrated::Simulation& sim) {
        const auto& s=sim.state();
        if(!valid_building_identities(s))
            throw std::runtime_error("building identity invariant failed during evidence capture");
#ifdef PG_BUILDING_UPKEEP_PROBE
        // Repairs occur during the action phase. Unified paid repair uses
        // the committed tick; legacy repair records the pre-advance tick.
        // Emit before construction events created after clock advance.
        for(unsigned i=0;i<construction::site_count;++i) {
            const auto& site=s.sites.sites[i];
            if(construction::kind_at(i)!=construction::hut||
               site.stage!=construction::Stage::complete)continue;
            const auto& condition=s.shelter_conditions[i];
            if(condition.last_repair<last_repair_[i])
                throw std::runtime_error("building repair history moved backwards");
            if(condition.last_repair>last_repair_[i]) {
                if(!s.world.tick||condition.last_repair!=
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
                    s.world.tick
#else
                    s.world.tick-1
#endif
                    )
                    throw std::runtime_error("repair timestamp is not from the just-completed tick");
                if(!s.upkeep.last_worker[i])
                    throw std::runtime_error("repair timestamp lacks worker provenance");
                event_row(s,i,condition.last_repair,"repaired",0,s.upkeep.last_worker[i]);
            }
            last_repair_[i]=condition.last_repair;
        }
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(s.sites.event_count>s.sites.events.size())throw std::runtime_error("construction event batch overflow");
        for(unsigned i=0;i<s.sites.event_count;++i){
            const auto& event=s.sites.events[i];
#else
        const auto& event=sim.observation().construction_event;
        if(event.kind!=construction::EventKind::none) {
#endif
            const int slot=building_site_for_event(s,event);
            if(slot<0)throw std::runtime_error("construction event has no unique site identity");
            if(event.kind==construction::EventKind::started&&
               s.sites.sites[unsigned(slot)].started!=s.world.tick)
                throw std::runtime_error("building start event tick does not establish identity");
            event_row(s,unsigned(slot),s.world.tick,building_event_name(event.kind),event.builder,0);
        }
    }
    void snapshot(const integrated::State& s) {
        write_building_snapshot(samples_,counts_,s);
        events_.flush();
        samples_.flush();
        counts_.flush();
        if(!events_||!samples_||!counts_)
            throw std::runtime_error("building evidence flush failed");
    }
};

}
