#pragma once
#include "lab_full_statistics_types.hpp"
#include "../core/integrated_world.hpp"
#include <limits>
#include <stdexcept>

namespace genesis::lab::full_engine {
inline void capture_population(const integrated::State& state,YearRow& row,
                               const HistorySummary* history=nullptr) {
    const auto& world=state.world;
    const HistorySummary empty{};
    const auto& external=history?*history:empty;
    if(world.next_citizen_id<3||world.descendant_count>descendant_capacity||
       world.archive_count>history_capacity||
       external.external_count>world.next_citizen_id-3||
       world.next_citizen_id-3-external.external_count!=world.descendant_count+world.archive_count)
        throw std::runtime_error("lifetime population accounting mismatch");
    if(external.external_count>std::numeric_limits<std::uint64_t>::max()-world.archive_count)
        throw std::runtime_error("cumulative death count overflow");
    row.living=world.descendant_count+2;row.births=world.next_citizen_id-3;
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    row.genesis_count=state.garden.genesis_count;
    if(!row.genesis_count||row.genesis_count>row.births/genesis_cohort_size)
        throw std::runtime_error("invalid Genesis population counters");
    row.created=row.genesis_count*genesis_cohort_size;
    row.births-=row.created;
#endif
    row.external_archive_count=external.external_count;
    row.resident_archive_count=world.archive_count;
    row.deaths=external.external_count+world.archive_count;
    row.archive_count=row.deaths;row.pregnancies=world.pregnancy_count;
    row.lost_gestations=world.lost_gestations;
    auto add=[](std::uint64_t& total,std::uint64_t value) {
        if(value>std::numeric_limits<std::uint64_t>::max()-total)
            throw std::runtime_error("death-cause statistic overflow");
        total+=value;
    };
    add(row.starvation,external.external_causes[0]);
    add(row.dehydration,external.external_causes[1]);
    add(row.old_age,external.external_causes[2]);
    add(row.childbirth,external.external_causes[3]);
    add(row.disease,external.external_causes[4]);
    add(row.parental_childbirth,external.external_causes[5]);
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    add(row.wildlife_deaths,external.external_causes[6]);
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
    add(row.accident_deaths,external.external_causes[7]);
    add(row.violence_deaths,external.external_causes[8]);
    add(row.warfare_deaths,external.external_causes[9]);
    add(row.disaster_deaths,external.external_causes[10]);
#endif
    for(std::size_t i=0;i<world.archive_count;++i) {
        switch(world.archive[i].cause) {
        case DeathCause::starvation:add(row.starvation,1);break;
        case DeathCause::dehydration:add(row.dehydration,1);break;
        case DeathCause::old_age:add(row.old_age,1);break;
        case DeathCause::childbirth:add(row.childbirth,1);break;
        case DeathCause::disease:add(row.disease,1);break;
        case DeathCause::parental_childbirth:add(row.parental_childbirth,1);break;
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
        case DeathCause::wildlife:add(row.wildlife_deaths,1);break;
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
        case DeathCause::accident:add(row.accident_deaths,1);break;
        case DeathCause::violence:add(row.violence_deaths,1);break;
        case DeathCause::warfare:add(row.warfare_deaths,1);break;
        case DeathCause::disaster:add(row.disaster_deaths,1);break;
#endif
        default:throw std::runtime_error("unknown resident death cause");
        }
    }
    std::uint64_t causes=0,external_total=0;
    for(const auto value:{row.starvation,row.dehydration,row.old_age,row.childbirth,
                          row.disease,row.parental_childbirth})add(causes,value);
#ifdef PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
    add(causes,row.wildlife_deaths);
#endif
#ifdef PG_LAB_SHARED_HAZARD_EXPERIMENT
    add(causes,row.accident_deaths);
    add(causes,row.violence_deaths);
    add(causes,row.warfare_deaths);
    add(causes,row.disaster_deaths);
#endif
    for(const auto value:external.external_causes)add(external_total,value);
    if(causes!=row.deaths||external_total!=external.external_count)
        throw std::runtime_error("cumulative death-cause accounting mismatch");
    for(std::size_t i=0;i<world.descendant_count;++i) {
        switch(life_stage(world.descendants[i],world.tick)) {
        case LifeStage::infant:++row.infants;break;
        case LifeStage::child:++row.children;break;
        case LifeStage::adolescent:++row.adolescents;break;
        case LifeStage::adult:++row.adults;break;
        case LifeStage::elder:++row.elders;break;
        }
    }
    const auto headroom=admission_headroom(world);
    row.active_remaining=headroom.active_remaining;
    row.history_remaining=headroom.history_remaining;
    row.gestation_remaining=headroom.gestation_remaining;
    row.capacity_limit=capacity_limit(headroom);
    for(const auto& tile:world.tiles) {
        row.food+=tile.food;row.water+=tile.water;row.wood+=tile.wood;row.stone+=tile.stone;
    }
    row.wildlife=wildlife::population(state.wild);
    row.fish=freshwater::population(state.fish);
}
}
