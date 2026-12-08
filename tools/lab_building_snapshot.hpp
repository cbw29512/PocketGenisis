#pragma once
#include "lab_building_identity.hpp"
#include <ostream>
#include <stdexcept>

namespace genesis::lab {
inline void write_building_snapshot(std::ostream& samples,std::ostream& counts,
                                   const integrated::State& s) {
        if(!valid_building_identities(s))
            throw std::runtime_error("invalid building identities at snapshot boundary");
        unsigned site_count=0;
        for(unsigned i=0;i<construction::site_count;++i) {
            const auto& site=s.sites.sites[i];
            if(site.stage==construction::Stage::empty)continue;
            ++site_count;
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
            samples<<s.world.tick<<','<<site.started<<','<<blueprint.name<<','<<i<<','
                    <<site.tile<<','<<x<<','<<y<<','<<site.started<<','<<site.finished<<','
                    <<site.last_work<<',';
            if(active_builder)samples<<active_builder;
            samples<<','<<building_stage_name(site.stage)<<','<<unsigned(site.work)<<','
                    <<blueprint.work<<',';
#ifdef PG_SHELTER_CONDITION_PROBE
            if(kind==construction::hut&&infrastructure::matches(s.shelter_conditions[i],site))
                samples<<s.shelter_conditions[i].remaining;
#endif
            samples<<',';
#ifdef PG_SHELTER_CONDITION_PROBE
            if(kind==construction::hut&&infrastructure::matches(s.shelter_conditions[i],site))
                samples<<s.shelter_conditions[i].last_repair;
#endif
            samples<<',';
#ifdef PG_BUILDING_UPKEEP_PROBE
            if(kind==construction::hut&&s.upkeep.last_worker[i])
                samples<<s.upkeep.last_worker[i];
#endif
            samples<<',';
#ifdef PG_BUILDING_UPKEEP_PROBE
            if(kind==construction::hut) {
                const auto& role=s.upkeep.roles[i];
                if(role.manager)samples<<role.manager;
                samples<<','<<role.since<<','<<role.last_near<<','<<role.assignments<<','<<role.vacancies;
            }
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            else if((kind==construction::store||kind==construction::enclosure)&&
                    site.stage==construction::Stage::complete){
                const auto& role=kind==construction::store?
                    multi_field::store_position(s.farms,construction::store_index(i)):
                    multi_field::herder_position(s.farms,construction::enclosure_index(i));
                if(role.manager)samples<<role.manager;
                samples<<','<<role.since<<','<<role.last_near<<','<<role.assignments<<','<<role.vacancies;
            }
            else if(kind==construction::field&&site.stage==construction::Stage::complete){
                for(unsigned field=0;field<construction::field_count;++field){
                    if(construction::field_slot(field)!=i)continue;
                    const auto& role=s.farms.roles[field];
                    if(role.manager)samples<<role.manager;
                    samples<<','<<role.since<<','<<role.last_near<<','<<role.assignments<<','<<role.vacancies;
                    break;
                }
            }
#endif
            else samples<<",,,,";
#else
            samples<<",,,,";
#endif
#ifdef PG_HOUSING_OCCUPANCY_PROBE
            if(kind==construction::hut&&site.stage==construction::Stage::complete) {
                samples<<','<<housing::occupied(s.residences,i)<<','<<housing::beds_per_hut;
            } else samples<<",,";
#else
            samples<<",,";
#endif
#ifdef PG_LAB_FARM_POSITION_EXPERIMENT
            samples<<',';
            if(kind==construction::store)samples<<multi_field::store_position(s.farms,construction::store_index(i)).review.last_age;
            else if(kind==construction::enclosure)samples<<multi_field::herder_position(s.farms,construction::enclosure_index(i)).review.last_age;
            else if(kind==construction::field){
                for(unsigned j=0;j<construction::field_count;++j)
                    if(construction::field_slot(j)==i)samples<<s.farms.roles[j].review.last_age;
            }
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            if(!construction::tools::valid(site.implement))
                throw std::runtime_error("invalid construction tool ledger");
            samples<<','<<unsigned(site.implement.remaining)<<','<<site.implement.crafted
                   <<','<<site.implement.assisted;
            // Expose the actual persisted housing and workplace anchors
            // for independent citizenship replay, not inferred residents.
            samples<<','<<(kind==construction::store?construction::store_index(i)+1:0);
            unsigned field_index=0;
            if(kind==construction::field)
                for(unsigned j=0;j<construction::field_count;++j)
                    if(construction::field_slot(j)==i)field_index=j+1;
            samples<<','<<field_index;
            for(unsigned bed=0;bed<housing::beds_per_hut;++bed)
                samples<<','<<(kind==construction::hut?s.residences.beds[i][bed].id:0);
#endif
            samples<<'\n';
        }
        counts<<s.world.tick<<','<<site_count<<'\n';
}
}
