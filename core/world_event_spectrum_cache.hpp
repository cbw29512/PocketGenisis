#pragma once
#include "world_event_spectrum_effects.hpp"

namespace genesis::event_spectrum {
// Derived state only: exactly one-year modifiers mean only this year's
// and last year's proposals can be active. No per-Pixel event timers.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned rules_version=4;
#else
inline constexpr unsigned rules_version=2;
#endif
using Rates=annual_world::Rates;
inline Rates combine(const Proposal& current,const Proposal& previous,
                     std::uint64_t tick) noexcept {
    const auto a=active_rates(current,tick),b=active_rates(previous,tick);
    // Each unified D10 rate is between 90 and 110; subtract the shared
    // baseline once. Opposite modifiers cancel, equal modifiers stack.
    return {a.food+b.food-100,a.water+b.water-100,a.wood+b.wood-100,
            a.fish_births+b.fish_births-100,a.wild_births+b.wild_births-100,
            a.disease_exposure+b.disease_exposure-100,
            a.winter_forage+b.winter_forage-100,
            a.summer_evaporation+b.summer_evaporation-100,
            a.livestock_births+b.livestock_births-100};
}
inline bool same_rates(const Rates& a,const Rates& b) noexcept {
    return a.food==b.food&&a.water==b.water&&a.wood==b.wood&&
        a.fish_births==b.fish_births&&a.wild_births==b.wild_births&&
        a.disease_exposure==b.disease_exposure&&a.winter_forage==b.winter_forage&&
        a.summer_evaporation==b.summer_evaporation&&a.livestock_births==b.livestock_births;
}
struct RateCache {
    std::uint64_t seed{},year{},valid_from{},next_change{};
    std::array<Proposal,2> events{};
    Rates rates{};
    bool ready{};
    const Rates& at(std::uint64_t world_seed,std::uint64_t now) noexcept {
        if(ready&&seed==world_seed&&now>=valid_from&&now<next_change)return rates;
        const auto current=annual_world::year_at(now);
        if(!ready||seed!=world_seed||year!=current){
            seed=world_seed;year=current;events={};
            for(std::size_t i=0;i<events.size()&&i<current;++i)
                events[i]=schedule(seed,current-i);
        }
        rates=combine(events[0],events[1],now);
        valid_from=now;ready=true;
        const auto limit=std::numeric_limits<std::uint64_t>::max();
        next_change=current>(limit-1)/ticks_per_year?limit:current*ticks_per_year+1;
        for(const auto& p:events){
            const auto duration=std::uint64_t(modifier(p.face).duration_years)*ticks_per_year;
            if(!p.year||!duration)continue;
            if(p.tick>now&&p.tick<next_change)next_change=p.tick;
            const auto expiry=duration>limit-p.tick?limit:p.tick+duration;
            if(expiry>now&&expiry<next_change)next_change=expiry;
        }
        return rates;
    }
};
}
