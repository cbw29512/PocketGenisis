#pragma once
#include "observer_population.hpp"
#include "../../core/admission_headroom.hpp"
#include "../../core/integrated_world.hpp"
#ifdef PG_GARDEN_SANCTUARY_PROBE
#include "../../core/garden_observer.hpp"
#endif
namespace genesis::observer {
// Text projections are kept apart from LCD painting and simulation logic.
// Each page uses the same cached row writer as the world overview.
template<class Line>
void people_page(const integrated::State& state,const Line& line){
    const auto p=population_stats(state.world);
    const auto headroom=admission_headroom(state.world);
    if(headroom.valid){
        line(0,48,90,30,"Active slots left: %u",unsigned(headroom.active_remaining));
        line(15,420,90,27,"History slots left: %u",unsigned(headroom.history_remaining));
    }else{
        line(0,48,90,30,"Capacity state invalid");
        line(15,420,90,27,"History: unavailable");
    }
    line(1,48,126,30,"Living: %u",unsigned(p.founders+p.descendants));
    line(2,48,150,30,"Immortal founders: %u",unsigned(p.founders));
    line(3,48,174,30,"Living descendants: %u",unsigned(p.descendants));
    line(4,48,198,30,"Live births: %u",unsigned(p.live_births));
    line(5,48,222,30,"Fatal births: %u",unsigned(p.fatal_births));
    line(6,48,246,30,"Pregnancies: %u",unsigned(p.pregnancies));
    line(7,48,270,30,"Lost gestations: %llu",(unsigned long long)p.lost_gestations);
#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
    line(8,420,126,27,"Created mortals: %u",unsigned(p.created));
#else
    line(8,420,126,27,"Mortal life stages");
#endif
    line(9,420,150,27,"Infants: %u",p.stages[0]);
    line(10,420,174,27,"Children: %u",p.stages[1]);
    line(11,420,198,27,"Teens: %u",p.stages[2]);
    line(12,420,222,27,"Adults: %u",p.stages[3]);
    line(13,420,246,27,"Elders: %u",p.stages[4]);
    line(14,420,270,27,"Death records: %u",unsigned(p.deaths));
}
template<class Line>
void deaths_page(const integrated::State& state,unsigned page,const Line& line){
    const auto p=population_stats(state.world);
    line(0,48,90,30,"Death records: %u",unsigned(p.deaths));
    for(unsigned i=0;i<death_cause_count;++i)
        line(i+1,48,126+int(i)*23,30,"%s: %u",death_labels[i],p.causes[i]);
    line(7,48,264,30,"Unknown: %u",unsigned(p.unknown));
    line(19,48,288,30,"Infant deaths (0-1y): %u",p.death_stages[0]);
    line(20,48,310,30,"Infant hunger: %u",p.infant_starvation);
    line(21,48,332,30,"Infant thirst: %u",p.infant_dehydration);
    line(22,420,310,27,"Child/teen: %u/%u",p.death_stages[1],p.death_stages[2]);
    line(23,420,332,27,"Adult/elder: %u/%u",p.death_stages[3],p.death_stages[4]);

    line(8,420,90,27,"Newest first %u/%u",page+1,unsigned(death_pages(p.deaths)));
    for(unsigned i=0;i<deaths_per_page;++i){
        const auto* d=death_at(state.world,page,i);
        const int y=104+int(i)*32;
        if(d){
            const auto age=biological_age_ticks(d->citizen,d->death_tick);
            line(9+i*2,420,y,27,"Pixel %llu",(unsigned long long)d->citizen.id);
            line(10+i*2,420,y+16,27,"%s %lluy%llum",cause_label(d->cause),
                (unsigned long long)(age/ticks_per_year),
                (unsigned long long)(age%ticks_per_year/(ticks_per_year/12)));
        }else{
            line(9+i*2,420,y,27,"%s","");
            line(10+i*2,420,y+15,27,"%s","");
        }
    }
}
// Show only fields actually preserved at death, not reconstructed guesses
// about historical weather, food stocks, or nearby animals.
template<class Line>
void death_detail(const World& world,std::uint64_t id,const Line& line){
    const auto* d=death_by_id(world,id);
    if(!d){line(0,48,90,58,"Death record not available");return;}
    const auto& c=d->citizen;
    const auto age=biological_age_ticks(c,d->death_tick);
    line(0,48,90,30,"Pixel %llu",(unsigned long long)c.id);
    line(1,48,112,30,"%s",cause_label(d->cause));
    line(2,48,136,30,"Age: %lluy %llum",(unsigned long long)(age/ticks_per_year),
        (unsigned long long)(age%ticks_per_year/(ticks_per_year/12)));
    line(3,48,160,30,"Death year: %llu",(unsigned long long)(d->death_tick/ticks_per_year+1));
    line(4,48,184,30,"Tick: %llu",(unsigned long long)d->death_tick);
    line(5,48,208,30,"Position: %u,%u",unsigned(c.x),unsigned(c.y));
    line(6,48,232,30,"Parent 1: %llu",(unsigned long long)c.parent1);
    line(7,48,256,30,"Parent 2: %llu",(unsigned long long)c.parent2);
    line(8,420,90,27,"Final recorded condition");
    line(9,420,114,27,"Health: %u",unsigned(c.health));
    line(10,420,138,27,"Hunger: %u",unsigned(c.hunger));
    line(11,420,162,27,"Thirst: %u",unsigned(c.thirst));
#ifdef PG_FATIGUE_PROBE
    line(12,420,186,27,"Fatigue: %u",unsigned(c.fatigue));
#endif
    unsigned active=0;
    for(const auto& disease:c.diseases)active+=disease.illness!=0;
    line(13,420,210,27,"Active illnesses: %u",active);
    line(14,420,234,27,"Snapshot, not full history");
}
template<class Line>
void garden_page(const integrated::State& state,const Line& line){
#ifdef PG_GARDEN_SANCTUARY_PROBE
    const auto& sanctuary=state.garden.sanctuary;
    const auto view=garden::inspect(state.world,sanctuary,sanctuary.x,sanctuary.y,
                                     state.knowledge.founder_archive);
    const char* phase=sanctuary.phase==founder_policy::Phase::founding?"Founding":
        sanctuary.phase==founder_policy::Phase::observing?"Observing":"Repopulating";
    unsigned archived=0;
    for(unsigned k=0;k<discovery::tech_count;++k)
        archived+=(view.archived&discovery::tech_bit(static_cast<discovery::Tech>(k)))!=0;
    line(0,48,90,30,"Garden of Eden");
    if(!view.available){line(1,48,116,30,"Garden view unavailable");return;}
    line(1,48,116,30,"Phase: %s",phase);
    line(2,48,140,30,"Founders: %u",unsigned(view.founders));
    line(3,48,164,30,"Mortal residents: %u",unsigned(view.mortals));
    line(4,48,188,30,"Total occupancy: %u",unsigned(view.total()));
    line(5,48,212,30,"Sanctuary tile: %u,%u",unsigned(sanctuary.x),unsigned(sanctuary.y));
    line(6,48,236,30,"Archived technologies: %u",archived);
    line(7,420,90,27,"Founder archive");
    unsigned row=0;
    for(unsigned k=0;k<discovery::tech_count;++k)
        if(view.archived&discovery::tech_bit(static_cast<discovery::Tech>(k))){
            const unsigned index=row++;
            line(8+index,420,116+int(index)*18,27,"%s",discovery::rules[k].name);
        }
    if(!archived) {
        line(8,420,116,27,"None recorded");
    }
    line(20,420,306,27,"Archive is not an active unlock");
#else
    (void)state;
    line(0,48,90,30,"Garden not enabled in this firmware");
#endif
}
template<class Line>
void progress_page(const integrated::State& state,const Line& line){
    line(0,48,90,30,"Actual discoveries");
    line(1,420,90,27,"Completed structures");
    unsigned row=0;
    for(unsigned i=0;i<discovery::tech_count;++i){
        const auto& record=state.knowledge.first[i];
        // Do not expose undiscovered technologies as achievements.
        if(record.founder){
            line(2+row,48,112+int(row)*20,30,"%s Y%llu F%u",
                discovery::rules[i].name,(unsigned long long)(record.tick/ticks_per_year+1),unsigned(record.founder));
            ++row;
        }
    }
    if(!row)line(2,48,112,30,"None yet");
    std::array<unsigned,construction::kind_count> counts{};
    for(unsigned i=0;i<construction::site_count;++i)
        if(state.sites.sites[i].stage==construction::Stage::complete)++counts[construction::kind_at(i)];
    for(unsigned i=0;i<construction::kind_count;++i)
        line(12+i,420,112+int(i)*23,27,"%s: %u",construction::blueprints[i].name,counts[i]);
    line(18,420,264,27,"Total: %u",construction::completed(state.sites));
}
}
