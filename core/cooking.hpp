#pragma once
#include "food_store.hpp"
#ifdef PG_LAB_WATER_TREATMENT_EXPERIMENT
#include "water_treatment.hpp"
#include "technology_effects.hpp"
#endif

namespace genesis::cooking {
inline constexpr unsigned bonus=6;
struct State {
    std::uint64_t meals{},wood{},relief{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint64_t extra_relief{};
    std::uint16_t benefit_credit{};
#endif
};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned effect_version=1;
struct MealEffect {unsigned relief{},extra{},credit{};};
inline constexpr MealEffect effect(unsigned hunger,unsigned level,unsigned credit) noexcept {
    if(hunger<=bonus)return {hunger,0,credit};
    const auto scaled=probability::fractional_benefit(bonus,level,credit);
    return {bonus+scaled.extra,scaled.extra,scaled.remainder};
}
#endif
inline bool valid(const State& s) noexcept {
    if(s.meals!=s.wood||s.relief<s.meals)return false;
    auto base=s.relief;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // At most 0.3 extra points per paid usable meal (level five).
    const auto fraction=(s.meals%10)*3000;
    const auto maximum=(s.meals/10)*3+fraction/probability::full;
    if(s.extra_relief>maximum||s.extra_relief>base||s.benefit_credit>=probability::full||
       (s.extra_relief==maximum&&s.benefit_credit>fraction%probability::full))return false;
    base-=s.extra_relief;
    if(base<s.meals)return false;
#endif
    // Avoid overflow of meals * bonus in long histories.
    if(!s.meals)return base==0;
    return base/s.meals<bonus||(base/s.meals==bonus&&base%s.meals==0);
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
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        if(provider.x>=width||provider.y>=height||recipient.x>=width||recipient.y>=height||
           !farm_distribution::accessible(w,fire.tile)||
           !farm_distribution::accessible(w,construction::location(provider))||
           !farm_distribution::accessible(w,construction::location(recipient)))return;
        const auto actual_level=technology_effects::retained(research,provider,discovery::cooking);
        const auto before_credit=cooked.benefit_credit;
        const auto planned=effect(recipient.hunger,actual_level.level,before_credit);
        if(before_credit>=probability::full||cooked.meals==UINT64_MAX||cooked.wood==UINT64_MAX||
           cooked.relief>UINT64_MAX-planned.relief||cooked.extra_relief>UINT64_MAX-planned.extra)return;
#endif
        auto& fuel=w.tiles[fire.tile].wood;
        if(!fuel) return;
        // Actual fuel expenditure, bounded additional nutrition; no new food.
#ifdef PG_LAB_CAREER_EVIDENCE
        const auto stocks=[&]() noexcept -> food_work::Stocks {
            return {0,0,0,fuel,recipient.hunger};
        };
        const auto before=stocks();
#endif
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto relief=planned.relief;
        cooked.benefit_credit=static_cast<std::uint16_t>(planned.credit);
        cooked.extra_relief+=planned.extra;
#else
        const auto relief=std::min<unsigned>(bonus,recipient.hunger);
#endif
        --fuel;recipient.hunger=static_cast<std::uint8_t>(recipient.hunger-relief);
        ++cooked.meals;++cooked.wood;cooked.relief+=relief;
#ifdef PG_LAB_CAREER_EVIDENCE
#ifdef PG_D1000_RESEARCH_PROBE
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto retained=actual_level;
#else
        const auto retained=technology_effects::retained(research,provider,discovery::cooking);
#endif
        const auto community=retained.community;
        const auto level=retained.level;
#else
        constexpr unsigned community=0,level=0;
#endif
        food_work::record({w.tick,provider.id,recipient.id,community,level,
            construction::location(provider),fire.tile,0,food_work::Task::cook,before,stocks(),
            fire.started,0,0
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
            ,0,0,before_credit,cooked.benefit_credit
#endif
            });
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
