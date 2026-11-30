#pragma once
#include "observer_summary.hpp"
#include <ostream>

namespace genesis::observer::balance {
// Observer-only counters, never serialized into or consulted by the world.
struct Health {
    std::uint64_t count{}, health{}, hunger{}, thirst{}, fatigue{};
    unsigned min_health{100}, critical{}, hungry{}, thirsty{}, ill{};
    unsigned food_deprived{}, water_deprived{};
    std::uint64_t food_exposure_sum{}, water_exposure_sum{};
    std::array<unsigned,disease_count> infected{}, immune{};
    void add(const Citizen& c) noexcept {
        ++count; health+=c.health; hunger+=c.hunger; thirst+=c.thirst;
        fatigue+=c.fatigue;
        min_health=std::min(min_health,unsigned(c.health));
        critical+=c.health<=20; hungry+=c.hunger>=80; thirsty+=c.thirst>=80;
        ill+=is_ill(c);
        food_deprived+=c.hunger==100; water_deprived+=c.thirst==100;
        food_exposure_sum+=c.food_exposure; water_exposure_sum+=c.water_exposure;
        for(unsigned i=0;i<disease_count;++i){
            infected[i]+=c.diseases[i].illness!=0;
            immune[i]+=c.diseases[i].immunity!=0;
        }
    }
};
struct DiseaseTotals {
    std::array<std::array<std::uint64_t,5>,disease_count> events{};
    static void observe(void* context,const DiseaseEvent& e) noexcept {
        auto& self=*static_cast<DiseaseTotals*>(context);
        const auto kind=static_cast<unsigned>(e.kind);
        if(e.strain<disease_count&&kind<5)++self.events[e.strain][kind];
    }
};
inline void health_row(std::ostream& out,std::uint64_t tick,
                       const char* group,const Health& h){
    // Sums plus denominators avoid rounding and distinguish empty cohorts.
    out<<"BALANCE_HEALTH_V1 tick="<<tick<<" group="<<group
       <<" count="<<h.count<<" health_sum="<<h.health
       <<" hunger_sum="<<h.hunger<<" thirst_sum="<<h.thirst
       <<" fatigue_sum="<<h.fatigue<<" min_health="<<(h.count?h.min_health:0)
       <<" critical="<<h.critical<<" hungry="<<h.hungry
       <<" thirsty="<<h.thirsty<<" ill="<<h.ill
       <<" food_deprived="<<h.food_deprived<<" water_deprived="<<h.water_deprived
       <<" food_exposure_remainder_sum="<<h.food_exposure_sum
       <<" water_exposure_remainder_sum="<<h.water_exposure_sum;
    for(unsigned i=0;i<disease_count;++i)
        out<<" infected_"<<i<<'='<<h.infected[i]<<" immune_"<<i<<'='<<h.immune[i];
    out<<'\n';
}
inline void snapshot(std::ostream& out,const integrated::State& s,
                     const DiseaseTotals& disease){
    const auto& w=s.world;
    const auto p=population_stats(w);
    const auto a=summarize(s);
    out<<"BALANCE_WORLD_V1 tick="<<w.tick<<" seed="<<w.seed
       <<" ticks_per_year="<<ticks_per_year<<" cadence="<<s.cadence
       <<" living="<<a.living<<" founders="<<p.founders
       <<" live_births="<<p.live_births<<" fatal_births="<<p.fatal_births
       <<" pregnancies="<<p.pregnancies<<" lost_gestations="<<p.lost_gestations
       <<" deaths="<<p.deaths<<" food="<<a.food<<" water="<<a.water
       <<" wood="<<a.wood<<" stone="<<a.stone<<" wild="<<a.wild
       <<" fish="<<a.fish<<" buildings="<<a.buildings
       <<" fields="<<multi_field::completed(s.sites)
       <<" harvests="<<multi_field::harvests(s.farms)
       <<" discoveries="<<a.discoveries<<" research_attempts="<<s.knowledge.attempts
       <<" research_successes="<<s.knowledge.successes
       <<" research_failures="<<s.knowledge.failures
       <<" research_abandoned="<<s.knowledge.abandoned
       <<" carried_food_gathered="<<w.supplies.gathered_food
       <<" carried_food_consumed="<<w.supplies.consumed_food
       <<" carried_water_gathered="<<w.supplies.gathered_water
       <<" carried_water_consumed="<<w.supplies.consumed_water<<'\n';
    out<<"BALANCE_DEATHS_V1 tick="<<w.tick;
    constexpr const char* causes[]={"starvation","dehydration","old_age","fatal_birth","disease","parent_childbirth"};
    for(unsigned i=0;i<death_cause_count;++i)out<<' '<<causes[i]<<'='<<p.causes[i];
    out<<" unknown="<<p.unknown;
    constexpr const char* groups[]={"infant","child","adolescent","adult","elder"};
    for(unsigned i=0;i<5;++i)out<<" deaths_"<<groups[i]<<'='<<p.death_stages[i];
    out<<" infant_starvation="<<p.infant_starvation
       <<" infant_dehydration="<<p.infant_dehydration<<'\n';
    std::array<Health,5> cohorts{};
    Health founders{},mortals{};
    for(const auto& c:w.founders)founders.add(c);
    for(std::size_t i=0;i<p.descendants;++i){
        const auto& c=w.descendants[i];
        mortals.add(c); cohorts[unsigned(life_stage(c,w.tick))].add(c);
    }
    health_row(out,w.tick,"founders",founders);
    health_row(out,w.tick,"mortals",mortals);
    for(unsigned i=0;i<5;++i)health_row(out,w.tick,groups[i],cohorts[i]);
    for(unsigned i=0;i<disease_count;++i){
        const auto& d=disease.events[i];
        out<<"BALANCE_DISEASE_V1 tick="<<w.tick<<" strain="<<i
           <<" introductions="<<d[0]<<" transmissions="<<d[1]
           <<" recoveries="<<d[2]<<" fatal_pulses="<<d[3]
           <<" immunity_expired="<<d[4]<<'\n';
    }
    out<<"BALANCE_END_V1 tick="<<w.tick<<'\n';
}
}
