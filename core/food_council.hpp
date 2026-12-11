#pragma once
#include "farm_responsibility.hpp"
#include "career_policy.hpp"
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#include "civilization_collapse.hpp"
#endif

namespace genesis::food_council {
// Local cooperative institution, not sovereignty or a second population.
// The actual storekeeper convenes at least one nearby staffed field.
// No invented vote, recruitment, salary, new resources or military power.
inline constexpr unsigned version=3;
// Additive military authorization schema; civilian council law is unchanged.
inline constexpr unsigned mandate_version=1;
static_assert(construction::field_count<32,"bounded council field mask");
inline constexpr unsigned field_mask=(1u<<construction::field_count)-1;
struct Jurisdiction {
    std::uint64_t chair{},store{};
    unsigned fields{};
};
struct State {
    std::uint64_t chair{},since{},formed{},ended{},coordinated{};
    std::uint64_t last_tick{},last_actor{},last_chair{};
    unsigned last_field{},last_task{};
    // Immutable physical store identity, not a claimed territory.
    std::uint64_t store{},last_store{};
    unsigned fields{};
    // Permission belongs to this office term; it creates no people or assets.
    std::uint64_t mandate_since{},mandate_last_decision{};
};
inline bool near(const Citizen& c,const construction::Site& site) noexcept {
    return workplace_responsibility::distance(c,site)<=workplace_responsibility::local_radius;
}
// The existing physical store slots bound the institution catalog. Each
// slot owns its history independently, including after loss of leadership.
template<class Farms>
inline auto& at(Farms& farms,unsigned i) noexcept {
    return i?farms.extra_councils[i-1]:farms.council;
}
using Jurisdictions=std::array<Jurisdiction,construction::store_count>;
template<class Farms>
inline Jurisdictions jurisdictions(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto eligible=[&](std::uint64_t id,workplace_responsibility::Role role) noexcept {
        const auto* c=live_citizen(w,id);
        return c&&workplace_responsibility::qualified(w,knowledge,*c,role)&&
            !(sanctuary&&founder_policy::contains(*sanctuary,c->x,c->y));
    };
    Jurisdictions result{};
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& store=sites.sites[construction::store_slot(i)];
        const auto chair=i?farms.extra_storekeepers[i-1].manager:farms.storekeeper.manager;
        if(store.stage!=construction::Stage::complete||!store.started||
           !store.finished||store.finished>w.tick||
           !farm_distribution::accessible(w,store.tile)||
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           civilization_collapse::blocked(w,store.tile)||
#endif
           (sanctuary&&founder_policy::contains(*sanctuary,store.tile%width,store.tile/width))||
           !eligible(chair,workplace_responsibility::Role::storekeeper))continue;
        const auto* leader=live_citizen(w,chair);
        if(leader&&near(*leader,store))result[i]={chair,store.started,0};
    }
    for(unsigned field=0;field<farms.roles.size();++field){
        const auto& plot=sites.sites[construction::field_slot(field)];
        const auto manager=farms.roles[field].manager;
        if(plot.stage!=construction::Stage::complete||!plot.started||
           !plot.finished||plot.finished>w.tick||!farm_distribution::accessible(w,plot.tile)||
           (sanctuary&&founder_policy::contains(*sanctuary,plot.tile%width,plot.tile/width))||
           !eligible(manager,workplace_responsibility::Role::farmer))continue;
        const auto* member=live_citizen(w,manager);
        if(!member||!near(*member,plot))continue;
        unsigned best=construction::store_count;
        unsigned best_distance=workplace_responsibility::local_radius+1;
        for(unsigned i=0;i<result.size();++i){
            if(!result[i].chair||result[i].chair==manager)continue;
            const auto& store=sites.sites[construction::store_slot(i)];
            const auto distance=unsigned(std::abs(int(plot.tile%width)-int(store.tile%width))+
                                         std::abs(int(plot.tile/width)-int(store.tile/width)));
            // One field, one jurisdiction. Closest eligible store wins;
            // deterministic physical slot order breaks exact distance ties.
            if(distance<best_distance){best=i;best_distance=distance;}
        }
        if(best<result.size())result[best].fields|=1u<<field;
    }
    for(auto& local:result)if(!local.fields)local={};
    return result;
}
// Compatibility for the first physical store, not a global authority.
template<class Farms>
inline Jurisdiction jurisdiction(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return jurisdictions(w,knowledge,sites,farms,sanctuary)[0];
}
template<class Farms>
inline std::uint64_t eligible_chair(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    return jurisdiction(w,knowledge,sites,farms,sanctuary).chair;
}
inline bool matches(const State& s,const Jurisdiction& j) noexcept {
    return s.chair==j.chair&&s.store==j.store&&s.fields==j.fields;
}
inline bool valid(const State& s,std::uint64_t tick) noexcept {
    if(s.ended>s.formed||s.formed-s.ended!=unsigned(bool(s.chair))||
       bool(s.chair)!=bool(s.since)||s.since>tick||s.last_tick>tick||
       (s.chair&&s.chair<3)||bool(s.chair)!=bool(s.store)||
       bool(s.chair)!=bool(s.fields)||(s.fields&~field_mask)||s.store>s.since)return false;
    if(s.mandate_last_decision>tick||(s.mandate_last_decision&&!s.formed)||
       (s.mandate_since&&(!s.chair||s.mandate_since<s.since||
                          s.mandate_since!=s.mandate_last_decision)))return false;
    if(!s.coordinated)return !s.last_tick&&!s.last_actor&&!s.last_chair&&!s.last_field&&!s.last_task&&!s.last_store;
    return s.formed&&s.last_tick&&s.last_store&&s.last_store<=s.last_tick&&s.last_actor>=3&&s.last_chair>=3&&
        s.last_actor!=s.last_chair&&s.last_field<construction::field_count&&
        (s.last_task==unsigned(agriculture::Task::harvest)||
         s.last_task==unsigned(agriculture::Task::distribute));
}
// Validate the same exclusive physical authorities for live and staged
// state. A rejected batch cannot publish partial political changes.
template<class At>
inline bool valid_authorities(std::uint64_t tick,const At& get) noexcept {
    unsigned assigned=0;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& s=get(i);
        if(!valid(s,tick)||(s.fields&assigned))return false;
        assigned|=s.fields;
        if(s.chair)for(unsigned j=0;j<i;++j)
            if(get(j).chair==s.chair||get(j).store==s.store)return false;
    }
    return true;
}
template<class Farms>
inline bool valid_all(const Farms& farms,std::uint64_t tick) noexcept {
    return valid_authorities(tick,[&](unsigned i) noexcept -> const State& {return at(farms,i);});
}
template<class Farms>
inline bool matches_all(const Farms& farms,const Jurisdictions& expected) noexcept {
    for(unsigned i=0;i<expected.size();++i)
        if(!matches(at(farms,i),expected[i]))return false;
    return true;
}
inline bool transition(State& s,const Jurisdiction& next,std::uint64_t tick) noexcept {
    if(!valid(s,tick))return false;
    if(matches(s,next))return true;
    auto candidate=s;
    if(next.chair==s.chair&&next.store==s.store){
        candidate.fields=next.fields;
    }else{
        if((s.chair&&s.ended==UINT64_MAX)||(next.chair&&(!tick||s.formed==UINT64_MAX)))return false;
        if(s.chair)++candidate.ended;
        // A successor never inherits recruitment permission.
        candidate.mandate_since=0;
        candidate.chair=next.chair;candidate.store=next.store;candidate.fields=next.fields;
        candidate.since=next.chair?tick:0;
        if(next.chair)++candidate.formed;
    }
    if(!valid(candidate,tick))return false;
    s=candidate;return true;
}
template<class Farms>
inline bool reconcile(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!valid_all(farms,w.tick))return false;
    const auto next=jurisdictions(w,knowledge,sites,farms,sanctuary);
    std::array<State,construction::store_count> staged{};
    for(unsigned i=0;i<staged.size();++i){
        staged[i]=at(farms,i);
        if(!transition(staged[i],next[i],w.tick))return false;
    }
    // Reject overlaps and duplicate offices in the complete staged set.
    if(!valid_authorities(w.tick,[&](unsigned i) noexcept -> const State& {return staged[i];}))
        return false;
    for(unsigned i=0;i<staged.size();++i)at(farms,i)=staged[i];
    return true;
}
template<class Farms>
inline unsigned owner(const Farms& farms,unsigned field) noexcept {
    if(field<construction::field_count)
        for(unsigned i=0;i<construction::store_count;++i)
            if(at(farms,i).fields&(1u<<field))return i;
    return construction::store_count;
}
// Use the exact existing jurisdiction owner for bilateral local trade.
// The two real chairs give standing authorization only while both
// institutions still match their live staffed workplaces. Price and
// quantity are the existing bounded reciprocal stock terms, not a new roll.
template<class Farms>
inline food_barter::Authority trade_authority(const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,unsigned field,unsigned destination,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto source=owner(farms,field);
    if(source>=construction::store_count||destination>=construction::store_count||
       source==destination)return {};
    const auto& a=at(farms,source);const auto& b=at(farms,destination);
    if(!a.chair||!b.chair||a.chair==b.chair||a.store==b.store)return {};
    const auto live=jurisdictions(w,knowledge,sites,farms,sanctuary);
    if(!matches(a,live[source])||!matches(b,live[destination]))return {};
    return {a.store,b.store,a.chair,b.chair,source+1,destination+1,field+1};
}
// A reciprocal compact is a specific accepted trade agreement, not a
// military alliance. It remains active only under the same live chair
// terms; old trade history persists even when political consent expires.
template<class Farms>
inline bool active_compact(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,unsigned a,unsigned b,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    const auto index=food_barter::pair_index(a,b);
    if(index>=food_barter::pair_count)return false;
    if(a>b){const auto swap=a;a=b;b=swap;}
    const auto& pair=farms.market.relations[index];
    if(!pair.exchanges)return false;
    const auto& first=at(farms,a);const auto& second=at(farms,b);
    const auto actual=jurisdictions(w,knowledge,sites,farms,sanctuary);
    return first.chair&&second.chair&&matches(first,actual[a])&&matches(second,actual[b])&&
        first.store==pair.first&&second.store==pair.second&&
        first.chair==pair.first_chair&&second.chair==pair.second_chair&&
        // A returning chair starts a new term. Old receipts remain
        // historical, but only an actual new exchange can renew consent.
        pair.last_tick>=first.since&&pair.last_tick>=second.since;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
// A vacant physical farm can answer nearby reserve demand even before a
// council has a field manager. Select the nearest reachable store using
// the existing local jurisdiction radius and stable slot order.
struct VacancyDemand {unsigned pressure{};bool stocked{};};
template<class Farms>
inline VacancyDemand vacancy_demand(const World& w,const construction::State& sites,
        const storage::State& reserve,const Farms& farms,unsigned field) noexcept {
    if(field>=farms.roles.size()||farms.roles[field].manager)return {};
    const auto& plot=sites.sites[construction::field_slot(field)];
    if(plot.stage!=construction::Stage::complete||
       !farm_distribution::accessible(w,plot.tile))return {};
    unsigned best=construction::store_count;
    unsigned distance=workplace_responsibility::local_radius+1;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& store=sites.sites[construction::store_slot(i)];
        if(store.stage!=construction::Stage::complete||
           !farm_distribution::accessible(w,store.tile))continue;
        const auto d=unsigned(std::abs(int(plot.tile%width)-int(store.tile%width))+
                              std::abs(int(plot.tile/width)-int(store.tile/width)));
        if(d<distance){distance=d;best=i;}
    }
    if(best==construction::store_count)return {}; // Keep pre-store farming possible.
    const auto& stock=storage::local_state(reserve,best);
    if(!stock.target||!storage::valid_local(stock))return {};
    const auto end=stock.lots.expiry.begin()+stock.lots.count;
    const auto edible=unsigned(end-std::upper_bound(stock.lots.expiry.begin(),end,w.tick));
    const bool needs_food=storage::goal::refill(stock.refilling,edible,stock.target);
    return {needs_food?career::shortage_bps(stock.target,edible):0u,edible>=stock.target};
}
template<class Farms>
inline unsigned vacancy_pressure(const World& w,const construction::State& sites,
        const storage::State& reserve,const Farms& farms,unsigned field,
        agriculture::Task task) noexcept {
    if(task!=agriculture::Task::plant&&task!=agriculture::Task::tend&&
       task!=agriculture::Task::harvest)return 0;
    return vacancy_demand(w,sites,reserve,farms,field).pressure;
}
#endif
// Existing work admission still owns availability, actual paid inputs,
// one action, movement, and final task choice. Council only prioritizes
// its own field manager's nearby food output while the reserve needs it.
template<class Farms>
inline bool priority(const World& w,const construction::State& sites,
        const storage::State& reserve,const Farms& farms,const Citizen& c,
        unsigned field,agriculture::Task task) noexcept {
    const auto i=owner(farms,field);
    if(i>=construction::store_count||field>=farms.roles.size())return false;
    const auto& council=at(farms,i);
    if(!council.chair||farms.roles[field].manager!=c.id||c.id==council.chair)return false;
    const auto& plot=sites.sites[construction::field_slot(field)];
    if(plot.stage!=construction::Stage::complete||
       !farm_distribution::accessible(w,plot.tile)||!near(c,plot))return false;
    const auto manager=i?farms.extra_storekeepers[i-1].manager:farms.storekeeper.manager;
    const auto& store=sites.sites[construction::store_slot(i)];
    if(manager!=council.chair||store.started!=council.store)return false;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    // Refuse stale authority even before end-of-tick reconciliation.
    if(civilization_collapse::blocked(w,store.tile))return false;
#endif
    const auto distance=std::abs(int(plot.tile%width)-int(store.tile%width))+
                        std::abs(int(plot.tile/width)-int(store.tile/width));
    const auto& stock=storage::local_state(reserve,i);
    if(unsigned(distance)>workplace_responsibility::local_radius||
       !stock.refilling||!stock.target||stock.balance>=stock.target||
       store.stage!=construction::Stage::complete||
       !farm_distribution::accessible(w,store.tile)||!near(c,store))return false;
    return task==agriculture::Task::harvest||
        (task==agriculture::Task::distribute&&
         farm_distribution::destination(w,sites,plot.tile)==int(store.tile));
}
inline bool record(State& s,std::uint64_t tick,std::uint64_t actor,unsigned field,
                   agriculture::Task task) noexcept {
    if(!s.chair||s.coordinated==UINT64_MAX||tick<=s.last_tick||actor<3||
       actor==s.chair||field>=construction::field_count||!s.store||!(s.fields&(1u<<field))||
       (task!=agriculture::Task::harvest&&task!=agriculture::Task::distribute))return false;
    ++s.coordinated;s.last_tick=tick;s.last_actor=actor;s.last_chair=s.chair;
    s.last_field=field;s.last_task=unsigned(task);s.last_store=s.store;return true;
}
}
