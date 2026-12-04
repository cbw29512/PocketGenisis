#pragma once
#include "../core/integrated_world.hpp"
#include <fstream>
#include <stdexcept>
#include <string>

namespace genesis::lab {
inline const char* building_stage_name(construction::Stage stage) noexcept {
    switch(stage) {
        case construction::Stage::empty:return "empty";
        case construction::Stage::building:return "building";
        case construction::Stage::complete:return "complete";
        case construction::Stage::abandoned:return "abandoned";
    }
    return "invalid";
}
inline const char* building_event_name(construction::EventKind kind) noexcept {
    switch(kind) {
        case construction::EventKind::started:return "started";
        case construction::EventKind::resumed:return "resumed";
        case construction::EventKind::completed:return "completed";
        case construction::EventKind::abandoned:return "abandoned";
        case construction::EventKind::none:return "none";
    }
    return "invalid";
}
inline bool valid_building_identities(const integrated::State& s) noexcept {
    for(unsigned i=0;i<construction::site_count;++i) {
        const auto& site=s.sites.sites[i];
        if(site.stage==construction::Stage::empty)continue;
        const auto required=construction::blueprints[construction::kind_at(i)].work;
        if(!site.started||site.started>s.world.tick||site.tile>=s.world.tiles.size()||
           site.work>required||site.last_work<site.started||site.last_work>s.world.tick||
           unsigned(site.stage)>unsigned(construction::Stage::abandoned))return false;
        if(site.stage==construction::Stage::building&&site.finished)return false;
        if((site.stage==construction::Stage::complete||site.stage==construction::Stage::abandoned)&&
           (site.finished<site.started||site.finished>s.world.tick))return false;
        if(site.stage==construction::Stage::complete&&site.work!=required)return false;
        if(site.stage==construction::Stage::building&&site.work>=required)return false;
        for(unsigned j=0;j<i;++j)
            if(s.sites.sites[j].stage!=construction::Stage::empty&&
               s.sites.sites[j].started==site.started)return false;
    }
    return true;
}
inline int building_site_for_event(const integrated::State& s,
                                   const construction::Event& event) noexcept {
    int found=-1;
    for(unsigned i=0;i<construction::site_count;++i) {
        const auto& site=s.sites.sites[i];
        if(site.stage==construction::Stage::empty||site.tile!=event.tile||
           construction::kind_at(i)!=static_cast<construction::Kind>(event.type))continue;
        if(found>=0)return -2;
        found=static_cast<int>(i);
    }
    return found;
}

class BuildingEvidence {
    std::ofstream events_,samples_;
    std::array<std::uint64_t,construction::site_count> last_repair_{};

    void event_row(const integrated::State& s,unsigned slot,const char* event,
                   std::uint64_t builder,std::uint64_t repairer) {
        const auto& site=s.sites.sites[slot];
        const auto kind=construction::kind_at(slot);
        const auto& blueprint=construction::blueprints[kind];
        const auto x=unsigned(site.tile%width),y=unsigned(site.tile/width);
        events_<<s.world.tick<<','<<event<<','<<site.started<<','<<blueprint.name<<','
               <<slot<<','<<site.tile<<','<<x<<','<<y<<','<<site.started<<','
               <<site.finished<<',';
        if(builder)events_<<builder;
        events_<<','<<unsigned(site.work)<<','<<blueprint.work<<','
               <<building_stage_name(site.stage)<<',';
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
        events_(prefix+".buildings.csv"),samples_(prefix+".building-samples.csv") {
        events_.exceptions(std::ios::badbit|std::ios::failbit);
        samples_.exceptions(std::ios::badbit|std::ios::failbit);
        events_<<"tick,event_kind,building_local_id,building_kind,site_slot,tile,x,y,"
                 "started_tick,finished_tick,builder_id,work,required_work,stage,"
                 "condition_percent,repairer_id\n";
        samples_<<"tick,building_local_id,building_kind,site_slot,tile,x,y,started_tick,"
                   "finished_tick,last_work_tick,builder_id,stage,work,required_work,"
                   "condition_percent,last_repair_tick,last_repairer_id,manager_id,"
                   "manager_since,manager_assignments,manager_vacancies,occupied_beds,bed_capacity\n";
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
        const auto& event=sim.observation().construction_event;
        if(event.kind!=construction::EventKind::none) {
            const int slot=building_site_for_event(s,event);
            if(slot<0)throw std::runtime_error("construction event has no unique site identity");
            if(event.kind==construction::EventKind::started&&
               s.sites.sites[unsigned(slot)].started!=s.world.tick)
                throw std::runtime_error("building start event tick does not establish identity");
            event_row(s,unsigned(slot),building_event_name(event.kind),event.builder,0);
        }
#ifdef PG_BUILDING_UPKEEP_PROBE
        for(unsigned i=0;i<construction::site_count;++i) {
            const auto& site=s.sites.sites[i];
            if(construction::kind_at(i)!=construction::hut||
               site.stage!=construction::Stage::complete)continue;
            const auto& condition=s.shelter_conditions[i];
            if(condition.last_repair<last_repair_[i])
                throw std::runtime_error("building repair history moved backwards");
            if(condition.last_repair>last_repair_[i]) {
                if(condition.last_repair!=s.world.tick||!s.upkeep.last_worker[i])
                    throw std::runtime_error("repair timestamp lacks current worker provenance");
                event_row(s,i,"repaired",0,s.upkeep.last_worker[i]);
            }
            last_repair_[i]=condition.last_repair;
        }
#endif
    }

    void snapshot(const integrated::State& s) {
        if(!valid_building_identities(s))
            throw std::runtime_error("invalid building identities at snapshot boundary");
        for(unsigned i=0;i<construction::site_count;++i) {
            const auto& site=s.sites.sites[i];
            if(site.stage==construction::Stage::empty)continue;
            const auto kind=construction::kind_at(i);
            const auto& blueprint=construction::blueprints[kind];
            const auto x=unsigned(site.tile%width),y=unsigned(site.tile/width);
            const std::uint64_t active_builder=site.stage==construction::Stage::building?
#ifdef PG_D1000_RESEARCH_PROBE
                (site.builder?site.builder:std::uint64_t(site.owner+1)):
#else
                std::uint64_t(site.owner+1):
#endif
                0;
            samples_<<s.world.tick<<','<<site.started<<','<<blueprint.name<<','<<i<<','
                    <<site.tile<<','<<x<<','<<y<<','<<site.started<<','<<site.finished<<','
                    <<site.last_work<<',';
            if(active_builder)samples_<<active_builder;
            samples_<<','<<building_stage_name(site.stage)<<','<<unsigned(site.work)<<','
                    <<blueprint.work<<',';
#ifdef PG_SHELTER_CONDITION_PROBE
            if(kind==construction::hut&&infrastructure::matches(s.shelter_conditions[i],site))
                samples_<<s.shelter_conditions[i].remaining;
#endif
            samples_<<',';
#ifdef PG_SHELTER_CONDITION_PROBE
            if(kind==construction::hut&&infrastructure::matches(s.shelter_conditions[i],site))
                samples_<<s.shelter_conditions[i].last_repair;
#endif
            samples_<<',';
#ifdef PG_BUILDING_UPKEEP_PROBE
            if(kind==construction::hut&&s.upkeep.last_worker[i])
                samples_<<s.upkeep.last_worker[i];
#endif
            samples_<<',';
#ifdef PG_BUILDING_UPKEEP_PROBE
            if(kind==construction::hut) {
                const auto& role=s.upkeep.roles[i];
                if(role.manager)samples_<<role.manager;
                samples_<<','<<role.since<<','<<role.assignments<<','<<role.vacancies;
            } else samples_<<",,,";
#else
            samples_<<",,,";
#endif
#ifdef PG_HOUSING_OCCUPANCY_PROBE
            if(kind==construction::hut) {
                samples_<<','<<housing::occupied(s.residences,i)<<','<<housing::beds_per_hut;
            } else samples_<<",";
#else
            samples_<<",";
#endif
            samples_<<'\n';
        }
        events_.flush();
        samples_.flush();
        if(!events_||!samples_)throw std::runtime_error("building evidence flush failed");
    }
};
}
