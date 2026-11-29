#pragma once
#include "construction_work.hpp"
#ifdef PG_RESERVE_GOAL_PROBE
#include "food_reserve_goal.hpp"
#endif

namespace genesis::storage {
inline constexpr unsigned capacity=64,local_surplus=24;
struct State {
    unsigned balance{};
#ifdef PG_RESERVE_GOAL_PROBE
    unsigned target{};
    bool refilling{};
#endif
    std::uint64_t deposited{},withdrawn{},spoiled{},assisted{};
};
inline bool valid(const State& s) noexcept {
    return
#ifdef PG_RESERVE_GOAL_PROBE
        s.target<=capacity&&(!s.refilling||s.balance<s.target)&&
#endif
        s.balance<=capacity&&s.assisted<=s.withdrawn&&s.deposited==s.withdrawn+s.spoiled+s.balance;
}
inline bool nearby(const construction::State& sites,const Citizen& c) noexcept {
    const auto& b=sites.sites[construction::store];
    return b.stage==construction::Stage::complete&&
        std::abs(int(c.x)-int(b.tile%width))+std::abs(int(c.y)-int(b.tile/width))<=1;
}
#ifdef PG_RESERVE_GOAL_PROBE
inline void refresh_goal(const World& w,const construction::State& sites,State& s) noexcept {
    if(w.tick%goal::survey_interval==0)s.target=goal::target(w,sites,capacity);
    s.refilling=goal::refill(s.refilling,s.balance,s.target);
}
#endif
inline bool can_deposit(const World& w,const construction::State& sites,const State& s,const Citizen& c) noexcept {
    return
#ifdef PG_RESERVE_GOAL_PROBE
        s.refilling&&s.balance<s.target&&
#endif
        c.id>=1&&c.id<=2&&discovery::available(c)&&nearby(sites,c)&&s.balance<capacity&&
        w.tiles[construction::location(c)].food>local_surplus;
}
inline bool deposit(World& w,const construction::State& sites,State& s,Citizen& c) noexcept {
    if(!can_deposit(w,sites,s,c)) return false;
    --w.tiles[construction::location(c)].food;++s.balance;++s.deposited;
#ifdef PG_RESERVE_GOAL_PROBE
    s.refilling=goal::refill(s.refilling,s.balance,s.target);
#endif
    return true;
}
struct ReserveFood {
    const construction::State& sites;
    State& reserve;
    bool operator()(World& w,Citizen& recipient,const Citizen& provider) const noexcept {
        // Shared fallback: caller has already attempted natural food at provider's tile.
        // Caregiver must be local to store and recipient; no remote transfers.
        if(!reserve.balance||recipient.hunger<12||recipient.action!=Action::idle||
           !nearby(sites,provider)||distance_between(recipient,provider)>1||
#ifdef PG_RESERVE_GOAL_PROBE
           (w.tiles[construction::location(provider)].food&&
            (reserve.refilling||reserve.balance<=reserve.target/2))) return false;
#else
           w.tiles[construction::location(provider)].food) return false;
#endif
        --reserve.balance;++reserve.withdrawn;
        if(recipient.id!=provider.id) ++reserve.assisted;
        satisfy_need(recipient,false);return true;
    }
    void after_food(World&,Citizen&,const Citizen&) const noexcept {}
    bool operator()(World& w,Citizen& c) const noexcept {
        return (*this)(w,c,c);
    }
};
inline void spoil(std::uint64_t tick,State& s) noexcept {
    if(tick&&tick%3600==0&&s.balance) {--s.balance;++s.spoiled;}
}
struct ReserveWork {
    const discovery::State& research;
    const construction::State& sites;
    const State& reserve;
    std::uint64_t cadence;
    bool operator()(const World& w,const Citizen& c) const noexcept {
        if(construction::ReserveWork{research,sites,cadence}(w,c)) return true;
        if(research.job.active||construction::active(sites)>=0) return false;
        return can_deposit(w,sites,reserve,c);
    }
};
template<class Food,class Recovery,class Work,class Renewal=NaturalFoodRenewal,class Validate=decltype(&valid_population)>
inline bool step_with_policies(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,const Food& food,const Recovery& recovery,const Work& work,const Renewal& renewal={},const Validate& validate=valid_population) noexcept {
    #ifdef PG_RESERVE_GOAL_PROBE
    refresh_goal(w,sites,reserve);
#endif
    const bool busy=research.job.active||construction::active(sites)>=0;
    if(!construction::step_with_policy(w,research,sites,p,re,ce,cadence,
            work,food,recovery,renewal,validate)) return false;
    if(!busy&&!research.job.active&&construction::active(sites)<0&&
        re.kind==discovery::EventKind::none&&ce.kind==construction::EventKind::none) {
        // One discretionary deposit per world tick; no overlapping research/build work.
        for(auto& c:w.founders) if(deposit(w,sites,reserve,c)) break;
    }
    spoil(w.tick,reserve);
#ifdef PG_RESERVE_GOAL_PROBE
    refresh_goal(w,sites,reserve);
#endif
    return true;
}
template<class Food,class Recovery=NoRecoveryBonus>
inline bool step_with_food(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence,const Food& food,const Recovery& recovery={}) noexcept {
    return step_with_policies(w,research,sites,reserve,p,re,ce,cadence,food,recovery,
                              ReserveWork{research,sites,reserve,cadence});
}
inline bool step(World& w,discovery::State& research,construction::State& sites,State& reserve,
                 Production& p,discovery::Event& re,construction::Event& ce,std::uint64_t cadence) noexcept {
    return step_with_food(w,research,sites,reserve,p,re,ce,cadence,ReserveFood{sites,reserve});
}
}
