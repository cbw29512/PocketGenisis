#pragma once
#include "technology_effects.hpp"
#include "career_role_registry.hpp"
#include "food_store.hpp"
namespace genesis::seasonal_observation {
inline constexpr unsigned version=1;
struct Receipt {
    std::uint64_t tick{},actor{},community{},building{},previous{};
    unsigned store{},tile{},season{},level{},food{},previous_food{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;inline void* context=nullptr;
inline technology_effects::Retained qualified(const World& w,const discovery::State& k,
        const Citizen& c,const founder_policy::Sanctuary* sanctuary,
        std::uint64_t tick) noexcept {
    if(!founder_policy::may_work(c,w.tick)||!discovery::available(c)||is_ill(c)||
       !land_walkable(w,c.x,c.y)||discovery::inside_sanctuary(c,sanctuary)||discovery::is_researcher(k,c.id)||
       !career::work_time::can_credit(c.career_time,unsigned(career::registry::Role::seasonal_observer),tick))return {};
    const auto* holder=discovery::holder_at(k,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::seasonal_observation)))return {};
    return technology_effects::retained(k,c,discovery::seasonal_observation);
}
inline bool due(const World& w,const construction::Site& site,const storage::LocalState& stock,
        const Citizen& c,std::uint64_t tick) noexcept {
    if(!tick||site.stage!=construction::Stage::complete||!site.started||!site.finished||site.finished>tick||
       !storage::reachable_at(w,site,c)||construction::location(c)!=site.tile||!storage::goal::required_at(w,site))return false;
    const auto season=calendar::simulation_season(tick,site.tile/width,height);
    const auto previous=stock.seasonal.observed[season];
    return !previous||(previous<tick&&previous/calendar::year_ticks<tick/calendar::year_ticks);
}
struct Offer {unsigned store{construction::store_count},pressure{},level{};};
inline Offer offer(const World& w,const discovery::State& k,const construction::State& sites,
        const storage::State& reserve,const Citizen& c,const founder_policy::Sanctuary* sanctuary,
        const std::array<std::uint64_t,construction::store_count>& claims) noexcept {
    if(w.tick==UINT64_MAX)return {};
    const auto known=qualified(w,k,c,sanctuary,w.tick+1);if(!known.level)return {};
    for(unsigned i=0;i<construction::store_count;++i)
        if(!claims[i]&&due(w,sites.sites[construction::store_slot(i)],storage::local_state(reserve,i),c,w.tick+1))
            return {i,career::scale,known.level};
    return {};
}
inline bool work(World& w,const discovery::State& k,const construction::State& sites,
        storage::State& reserve,Citizen& c,unsigned store,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(store>=construction::store_count)return false;
    const auto known=qualified(w,k,c,sanctuary,w.tick);
    auto& stock=storage::local_state(reserve,store);const auto& site=sites.sites[construction::store_slot(store)];
    if(!known.level||!due(w,site,stock,c,w.tick))return false;
    const auto season=calendar::simulation_season(w.tick,site.tile/width,height);
    auto& book=stock.seasonal;
    const auto before=book.observed[season];const unsigned old=book.food[season],food=w.tiles[site.tile].food;
    return career::registry::admit_paid_task(career::registry::Role::seasonal_observer,c,w.tick,[&]() noexcept {
        book.observed[season]=w.tick;book.food[season]=food;c.action=Action::prospect;
        if(sink)sink(context,{w.tick,c.id,known.community,site.started,before,store,site.tile,season,known.level,food,old});
        return true;
    });
}
// Only measured past seasons, never the coming winter's future stocks.
// A personally retained level tilts real pre-winter refill selection;
// capacity and existing demand remain unchanged.
inline unsigned planning_factor(const World& w,const discovery::State& k,const construction::Site& site,
        const storage::LocalState& stock,const Citizen& c,unsigned base) noexcept {
    if(site.stage!=construction::Stage::complete||site.tile>=w.tiles.size()||
       calendar::simulation_season(w.tick,site.tile/width,height)!=2)return base;
    const auto& b=stock.seasonal;
    if(!b.observed[2]||!b.observed[3]||b.observed[2]>w.tick||b.observed[3]>w.tick||
       w.tick-b.observed[2]>2*calendar::year_ticks||w.tick-b.observed[3]>2*calendar::year_ticks||
       b.food[3]>=b.food[2])return base;
    const auto* holder=discovery::holder_at(k,c.id);
    if(!holder||!(holder->known&discovery::tech_bit(discovery::seasonal_observation)))return base;
    const auto known=technology_effects::retained(k,c,discovery::seasonal_observation);
    return technology_effects::local_work_factor(base,known.level);
}
}
