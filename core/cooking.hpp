#pragma once
#include "food_store.hpp"
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
#include "water_treatment.hpp"
#include "technology_effects.hpp"
#endif

namespace genesis::cooking {
inline constexpr unsigned bonus=6;
struct State {std::uint64_t meals{},wood{},relief{};};
inline bool valid(const State& s) noexcept {
    return s.meals==s.wood&&s.relief>=s.meals&&s.relief<=s.meals*bonus;
}
struct MealPolicy {
    const discovery::State& research;
    const construction::State& sites;
    storage::State& reserve;
    State& cooked;
    bool operator()(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        return storage::ReserveFood{sites,reserve}(w,recipient,provider);
    }
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
    void treat_water(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        const auto& fire=sites.sites[construction::campfire];
        if(!founder_policy::may_work(provider,w.tick)||provider.health<50||
           recipient.action!=Action::drink||!recipient.health||
           fire.stage!=construction::Stage::complete||fire.tile>=w.tiles.size()||
           distance_between(recipient,provider)>1)return;
        const auto* holder=discovery::holder_at(research,provider.id);
        if(!holder||!(holder->known&discovery::tech_bit(discovery::water_boiling)))return;
        const auto retained=technology_effects::retained(research,provider,discovery::water_boiling);
        const int distance=std::abs(int(provider.x)-int(fire.tile%width))+
                           std::abs(int(provider.y)-int(fire.tile/width));
        if(distance<=1)water_treatment::pay(w,recipient,provider,retained.community,retained.level,fire.tile);
    }
#endif
    void after_food(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        const auto& fire=sites.sites[construction::campfire];
        // Knowledge belongs to the cook, not globally to the world.
#ifdef PG_D1000_RESEARCH_PROBE
        if(!founder_policy::may_work(provider,w.tick)||provider.health<50||
           !discovery::actor_knows(research,provider,discovery::cooking)||
#else
        if(provider.id<1||provider.id>2||provider.health<50||
           !(research.known[provider.id-1]&discovery::tech_bit(discovery::cooking))||
#endif
           fire.stage!=construction::Stage::complete||fire.tile>=w.tiles.size()||
           recipient.action!=Action::eat||!recipient.hunger||
           distance_between(recipient,provider)>1) return;
        const int distance=std::abs(int(provider.x)-int(fire.tile%width))+
                           std::abs(int(provider.y)-int(fire.tile/width));
        if(distance>1) return;
        auto& fuel=w.tiles[fire.tile].wood;
        if(!fuel) return;
        // Actual fuel expenditure, bounded additional nutrition; no new food.
#ifdef PG_LAB_CAREER_EVIDENCE
        const auto stocks=[&]() noexcept -> food_work::Stocks {
            return {0,0,0,fuel,recipient.hunger};
        };
        const auto before=stocks();
#endif
        const auto relief=std::min<unsigned>(bonus,recipient.hunger);
        --fuel;recipient.hunger=static_cast<std::uint8_t>(recipient.hunger-relief);
        ++cooked.meals;++cooked.wood;cooked.relief+=relief;
#ifdef PG_LAB_CAREER_EVIDENCE
#ifdef PG_D1000_RESEARCH_PROBE
        const auto retained=technology_effects::retained(research,provider,discovery::cooking);
        const auto community=retained.community;
        const auto level=retained.level;
#else
        constexpr unsigned community=0,level=0;
#endif
        food_work::record({w.tick,provider.id,recipient.id,community,level,
            construction::location(provider),fire.tile,0,food_work::Task::cook,before,stocks(),
            fire.started,0,0});
#endif
    }
};
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
inline void after_water(World& w,Citizen& recipient,const Citizen& provider,const MealPolicy& policy) noexcept {
    policy.treat_water(w,recipient,provider);
}
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool issue_service_ration(World& w,Citizen& c,const MealPolicy& policy) noexcept {
    return storage::issue_service_ration(w,c,storage::ReserveFood{policy.sites,policy.reserve});
}
#endif
#ifdef PG_STORE_USE_PROBE
inline bool allow_portable_food(const World& w,const Citizen& c,const MealPolicy& policy) noexcept {
    return storage::allow_portable_food(w,c,storage::ReserveFood{policy.sites,policy.reserve});
}
#endif
inline bool step(World& w,discovery::State& research,construction::State& sites,
                 storage::State& reserve,State& cooked,Production& p,
                 discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    return storage::step_with_food(w,research,sites,reserve,p,re,ce,cadence,
                                    MealPolicy{research,sites,reserve,cooked});
}
}
