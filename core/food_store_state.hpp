#pragma once
#include "construction_work.hpp"
#include <type_traits>
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "farm_distribution.hpp"
#include "season_calendar.hpp"
#endif
#ifdef PG_FOOD_BATCH_PROBE
#include "food_batch_ledger.hpp"
#endif
#if defined(PG_FOOD_DRYING_PROBE) && !defined(PG_FOOD_BATCH_PROBE)
#error "Drying requires age-aware stock accounting"
#endif
#ifdef PG_RESERVE_GOAL_PROBE
#include "food_reserve_goal.hpp"
#endif

namespace genesis::storage {
inline constexpr unsigned capacity=rules::capacity,local_surplus=rules::local_surplus;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
struct SeasonalBook {
    std::array<std::uint64_t,4> observed{};
    std::array<std::uint16_t,4> food{};
};
#endif
struct LocalState {
    unsigned balance{};
#ifdef PG_RESERVE_GOAL_PROBE
    unsigned target{};
    bool refilling{};
#endif
    std::uint64_t deposited{},withdrawn{},spoiled{},assisted{};
#ifdef PG_FOOD_BATCH_PROBE
    batches::Ledger lots{};
#endif
#ifdef PG_FOOD_DRYING_PROBE
    std::uint64_t drying_ready{},dried{},drying_fuel{},drying_failed{};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    std::uint64_t drying_expiry{}; // set once at paid admission, not completion
    SeasonalBook seasonal{};
#endif
#endif
};
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
struct State : LocalState {
    std::array<LocalState,construction::extra_stores> extra{};
};
#else
using State=LocalState;
#endif
template<class S> inline auto& local_state(S& s,unsigned index) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    using Local=std::conditional_t<std::is_const_v<S>,const LocalState,LocalState>;
    return index?s.extra[index-1]:static_cast<Local&>(s);
#else
    (void)index;return s;
#endif
}
template<class T> inline std::uint64_t total(const State& s,T LocalState::*field) noexcept {
    std::uint64_t n=0;
    for(unsigned i=0;i<construction::store_count;++i)n+=local_state(s,i).*field;
    return n;
}
inline unsigned pending(const LocalState& s) noexcept {
#ifdef PG_FOOD_DRYING_PROBE
    return s.drying_ready!=0;
#else
    (void)s;return 0;
#endif
}
inline bool valid_local(const LocalState& s) noexcept {
    // Validate using remaining budgets instead of overflow-prone sums.
    if(s.balance>capacity||pending(s)>capacity-s.balance||
       s.withdrawn>s.deposited||s.spoiled>s.deposited-s.withdrawn)return false;
#ifdef PG_FOOD_DRYING_PROBE
    if(s.dried>s.drying_fuel||s.drying_failed>s.drying_fuel-s.dried||
       s.drying_fuel-s.dried-s.drying_failed!=pending(s))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    for(unsigned i=0;i<4;++i)if(!s.seasonal.observed[i]&&s.seasonal.food[i])return false;
    if(s.drying_ready){
        if(s.drying_expiry<=s.drying_ready||!batches::valid_dried_life(s.drying_expiry-s.drying_ready))return false;
    }else if(s.drying_expiry)return false;
#endif
#endif
    return
#ifdef PG_RESERVE_GOAL_PROBE
        s.target<=capacity&&(!s.refilling||s.balance<s.target)&&
#endif
#ifdef PG_FOOD_BATCH_PROBE
        batches::valid(s.lots)&&s.lots.count==s.balance&&
#endif
#ifdef PG_FOOD_DRYING_PROBE
        true&&
#endif
        s.balance+pending(s)<=capacity&&s.assisted<=s.withdrawn&&
        s.deposited-s.withdrawn-s.spoiled==s.balance+pending(s);
}
inline bool valid(const State& s) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(!valid_local(local_state(s,i)))return false;
    return true;
}
inline bool valid_sites(const State& s,const construction::State& sites) noexcept {
    if(!valid(s))return false;
    for(unsigned i=1;i<construction::store_count;++i){
        const auto& f=local_state(s,i);
        if(sites.sites[construction::store_slot(i)].stage!=construction::Stage::complete&&
           (f.deposited||f.balance||pending(f)
#ifdef PG_RESERVE_GOAL_PROBE
            ||f.target||f.refilling
#endif
           ))return false;
    }
    return true;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool valid_seasonal(const World& w,const State& reserve,const construction::State& sites) noexcept {
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& site=sites.sites[construction::store_slot(i)];
        const auto& book=local_state(reserve,i).seasonal;
        for(unsigned season=0;season<4;++season){
            const auto tick=book.observed[season];
            if(!tick){if(book.food[season])return false;continue;}
            if(site.stage!=construction::Stage::complete||!site.finished||tick<site.finished||tick>w.tick||
               site.tile>=w.tiles.size()||calendar::simulation_season(tick,site.tile/width,height)!=season)return false;
        }
    }
    return true;
}
#endif
inline unsigned total_pending(const State& s) noexcept {
    unsigned n=0;for(unsigned i=0;i<construction::store_count;++i)n+=pending(local_state(s,i));return n;
}
inline bool nearby_at(const construction::Site& b,const Citizen& c) noexcept {
    return b.stage==construction::Stage::complete&&
        std::abs(int(c.x)-int(b.tile%width))+std::abs(int(c.y)-int(b.tile/width))<=1;
}
inline bool nearby(const construction::State& sites,const Citizen& c) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(nearby_at(sites.sites[construction::store_slot(i)],c))return true;
    return false;
}
// Shared physical admission for reserve work, meals and gathering policy.
// Retain the geometric helper for existing legacy consumers.
inline bool reachable_at(const World& w,const construction::Site& site,const Citizen& c) noexcept {
    if(site.tile>=w.tiles.size()||c.x>=width||c.y>=height||!nearby_at(site,c))return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    return c.x<width&&c.y<height&&
        farm_distribution::accessible(w,construction::location(c))&&
        farm_distribution::accessible(w,site.tile);
#else
    (void)w;return true;
#endif
}
inline bool reachable(const World& w,const construction::State& sites,const Citizen& c) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)
        if(reachable_at(w,sites.sites[construction::store_slot(i)],c))return true;
    return false;
}
#ifdef PG_RESERVE_GOAL_PROBE
inline void refresh_goal_at(const World& w,const construction::Site& site,LocalState& s) noexcept {
    if(w.tick%goal::survey_interval==0)s.target=std::min(capacity,goal::required_at(w,site));
    s.refilling=goal::refill(s.refilling,s.balance,s.target);
}
inline void refresh_goal(const World& w,const construction::State& sites,State& s) noexcept {
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(w.tick%goal::survey_interval==0){
        const auto targets=construction::store_targets(w,sites);
        for(unsigned i=0;i<construction::store_count;++i)local_state(s,i).target=targets[i];
    }
    for(unsigned i=0;i<construction::store_count;++i){
        auto& f=local_state(s,i);f.refilling=goal::refill(f.refilling,f.balance,f.target);
    }
#else
    refresh_goal_at(w,sites.sites[construction::store],s);
#endif
}
#endif
#ifdef PG_FOOD_BATCH_PROBE
inline void advance_local_batches(std::uint64_t tick,LocalState& s) noexcept {
    const auto lost=batches::expire(s.lots,tick);
    s.balance-=lost;s.spoiled+=lost;
#ifdef PG_FOOD_DRYING_PROBE
    if(s.drying_ready&&tick>=s.drying_ready){
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        const auto deadline=s.drying_expiry;
        s.drying_expiry=0;
#else
        const auto deadline=s.drying_ready+batches::dried_life;
#endif
        s.drying_ready=0;
        if(batches::add(s.lots,deadline)){++s.balance;++s.dried;}
        else {++s.spoiled;++s.drying_failed;}
        const auto expired=batches::expire(s.lots,tick);
        s.balance-=expired;s.spoiled+=expired;
    }
#endif
#ifdef PG_RESERVE_GOAL_PROBE
    s.refilling=goal::refill(s.refilling,s.balance,s.target);
#endif
}
inline void advance_batches(std::uint64_t tick,State& s) noexcept {
    for(unsigned i=0;i<construction::store_count;++i)advance_local_batches(tick,local_state(s,i));
}
#endif
inline void spoil(std::uint64_t tick,State& s) noexcept {
#ifdef PG_FOOD_BATCH_PROBE
    advance_batches(tick,s);
#else
    if(tick&&tick%3600==0&&s.balance) {--s.balance;++s.spoiled;}
#endif
}
}
