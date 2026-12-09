#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Finished military equipment belongs to the unified laboratory profile"
#endif
#include "world.hpp"
#include "live_population_lookup.hpp"
#include "founder_policy.hpp"
#include "land_movement.hpp"
#include "project_labor.hpp"
#include "career_role_registry.hpp"
#include "military_production_evidence.hpp"
#include <bitset>
#include <array>
#include <cstdint>

namespace genesis::military::equipment {
// Finished stock, not knowledge, recruits or a second population.
// Only the primitive and protective stock classes are admitted here;
// mounts, vehicles and other assets require their actual specialist owners.
inline constexpr unsigned version=9,capacity=unsigned(descendant_capacity);
static_assert(capacity<=UINT16_MAX);
enum class Kind : std::uint8_t { primitive=1,protective=2 };
struct Asset {
    std::uint64_t id{},organization{},producer{},completed{};
    std::uint16_t tile{},condition{},initial_condition{};
    Kind kind{};
    std::uint64_t holder{},assigned{};
};
struct Stock {
    std::array<Asset,capacity> assets{};
    std::uint16_t count{};
    std::uint64_t produced{},retired{},retired_protective{};
    production_trial::Record last_protective{};
    production_trial::Totals protective_trials{};
    std::vector<production::Receipt> protective_history{};
    production::Prefix protective_archived{};
};
inline constexpr std::size_t wire_limit=26+29+104+capacity*(6*8+3*2+1)+2+production::limit*production::wire_bytes+104+7*8;
inline bool valid_kind(Kind k) noexcept {
    return k==Kind::primitive||k==Kind::protective;
}
inline bool valid(const Stock& s,std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(!production_trial::valid(s.last_protective,tick,next_id)||
       !production_trial::valid(s.protective_trials)||
       bool(s.last_protective.tick)!=bool(s.protective_trials.attempts)||
       s.protective_trials.successes>s.produced||
       (s.last_protective.loss_roll&&
        !s.protective_trials.failures_by_face[s.last_protective.loss_roll-1])||
       (production_trial::succeeded(s.last_protective)&&!s.protective_trials.successes)||
       (s.last_protective.tick&&!production_trial::succeeded(s.last_protective)&&
        s.protective_trials.successes==s.protective_trials.attempts)||
       s.count>capacity||s.retired>s.produced||s.retired_protective>s.retired||
       s.produced-s.retired!=s.count)return false;
    production::Totals proof{};
    if(!production::summarize(s.protective_history,tick,next_id,proof,s.protective_archived)||
       !production::matches(proof.trials,s.protective_trials)||
       (s.protective_archived.totals.trials.attempts&&s.protective_history.empty())||
       s.protective_archived.totals.trials.successes>s.retired_protective||
       s.protective_archived.last_asset>s.produced||
       (!s.protective_history.empty()&&
        !production::matches(s.protective_history.back().trial,s.last_protective)))return false;
    std::uint64_t prior=0,previous_tick=0;
    for(unsigned i=0;i<s.count;++i){
        const auto& a=s.assets[i];
        if(a.id<=prior||a.id>s.produced||!a.organization||
           a.organization>a.completed||a.producer<3||a.producer>=next_id||
           !a.completed||a.completed>tick||a.completed<previous_tick||
           a.tile>=unsigned(width)*height||!valid_kind(a.kind)||
           !a.initial_condition||!a.condition||a.condition>a.initial_condition||
           bool(a.holder)!=bool(a.assigned)||
           (a.holder&&(a.holder<3||a.holder>=next_id||
            a.assigned<a.completed||a.assigned>tick)))
            return false;
        prior=a.id;previous_tick=a.completed;
    }
    return true;
}
inline bool replay_production(const Stock& s,std::uint64_t seed) noexcept {
    if(!production_trial::replay(s.last_protective,seed))return false;
    for(const auto& r:s.protective_history)
        if(!production_trial::replay(r.trial,seed))return false;
    return true;
}
// Cross-owner conservation, including paid failures. All current
// protective output must be traceable to the material and trial owners.
template<class Materials>
inline bool reconciles_protective_subset(const Stock& s,const Materials& m) noexcept {
    production::Totals proof{};
    if(!production::summarize(s.protective_history,UINT64_MAX,UINT64_MAX,proof,s.protective_archived)||
       !production::matches(proof.trials,s.protective_trials)||
       proof.used_a!=m.protective_hide||proof.used_b!=m.protective_binding||
       proof.scrap_a!=m.protective_hide_scrap||proof.scrap_b!=m.protective_binding_scrap||
       s.protective_trials.attempts!=m.protective_attempts||
       s.protective_trials.successes!=m.protective_assemblies||
       s.protective_trials.successes>s.produced||s.retired_protective>s.retired||
       s.retired>s.produced||s.produced-s.retired!=s.count||s.count>capacity)return false;
    unsigned live=0,expected_live=0;
    std::uint64_t retired=s.protective_archived.totals.trials.successes;
    for(unsigned i=0;i<s.count;++i)
        if(s.assets[i].kind==Kind::protective){
            if(s.assets[i].id<=s.protective_archived.last_asset)return false;
            ++expected_live;
        }
    for(const auto& r:s.protective_history){
        if(!r.asset)continue;
        if(r.asset>s.produced)return false;
        while(live<s.count&&s.assets[live].id<r.asset)++live;
        if(live<s.count&&s.assets[live].id==r.asset){
            const auto& a=s.assets[live++];
            if(a.kind!=Kind::protective||a.organization!=r.trial.organization||
               a.producer!=r.trial.actor||a.completed!=r.trial.tick||
               a.initial_condition!=r.condition)return false;
            --expected_live;
        }else ++retired;
    }
    return !expected_live&&retired==s.retired_protective;
}
// Full canonical proof still rejects all primitive output until its own
// qualified producer and independent input evidence exist. Subset
// verification cannot be substituted for this admission boundary.
template<class Materials>
inline bool reconciles_protective(const Stock& s,const Materials& m) noexcept {
    return s.protective_trials.successes==s.produced&&
        s.retired_protective==s.retired&&reconciles_protective_subset(s,m);
}
// Stage the finished record and the shared paid-work credit before
// invoking the material owner. The callback owns only the atomic input
// debit, not labor or asset creation. A failed callback must not mutate
// any input. Actual authority, local knowledge and facility are still
// required by the future production adapter; canonical admission is closed.
template<class Commit>
inline bool attempt(Stock& s,World& w,std::uint64_t organization,
        Citizen& worker,Kind kind,unsigned initial_condition,
        const founder_policy::Sanctuary* sanctuary,bool finished,
        const Commit& consume_inputs) noexcept {
    static_assert(noexcept(consume_inputs()),"equipment producer must not throw");
    if(!valid(s,w.tick,w.next_citizen_id)||s.count==capacity||
       s.produced==UINT64_MAX||!w.tick||!organization||organization>w.tick||
       worker.id<3||worker.id>=w.next_citizen_id||!worker.health||
       live_citizen(w,worker.id)!=&worker||worker.birth_tick>w.tick||
       biological_age_years(worker,w.tick)<18||worker.x>=width||worker.y>=height||
       !valid_kind(kind)||!initial_condition||initial_condition>UINT16_MAX||
       !sanctuary||!founder_policy::valid(*sanctuary)||
       founder_policy::contains(*sanctuary,worker.x,worker.y)||
       !land_walkable(w,worker.x,worker.y)||!founder_policy::may_work(worker,w.tick)||
       worker.action!=Action::idle||!project_labor::active||
       project_labor::blocked(w,worker.id)||!valid_career_time(worker,w.tick)||
       !valid_military_service(worker,w.tick))return false;
    // Reject corrupted or exhausted aggregate adult time before calling
    // any resource owner. The registry alone checks only its own counter.
    constexpr auto role=career::registry::Role::material_processor;
    auto staged=worker;
    if(!career::work_time::credit(staged.career_time,unsigned(role),w.tick)||
       !valid_career_time(staged,w.tick)||!valid_military_service(staged,w.tick))return false;
    const Asset next{s.produced+1,organization,worker.id,w.tick,
        static_cast<std::uint16_t>(unsigned(worker.y)*width+worker.x),
        static_cast<std::uint16_t>(initial_condition),
        static_cast<std::uint16_t>(initial_condition),kind};
    if(!career::registry::admit_paid_task(role,worker,w.tick,
        [&]() noexcept {
            if(!consume_inputs())return false;
            if(finished){s.assets[s.count++]=next;++s.produced;}
            worker.action=Action::process_material;
            return true;
        }))return false;
    project_labor::used(w,worker.id);
    return true;
}
// Existing controlled completion uses the same paid-work owner.
template<class Commit>
inline bool complete(Stock& s,World& w,std::uint64_t organization,
        Citizen& worker,Kind kind,unsigned initial_condition,
        const founder_policy::Sanctuary* sanctuary,const Commit& inputs) noexcept {
    return attempt(s,w,organization,worker,kind,initial_condition,sanctuary,true,inputs);
}
// Structural custody lookup does not imply military readiness or assignment.
inline const Asset* find(const Stock& s,std::uint64_t id) noexcept {
    if(!id||s.count>capacity)return nullptr;
    unsigned first=0,last=s.count;
    while(first<last){
        const auto mid=first+(last-first)/2;
        if(s.assets[mid].id<id)first=mid+1;else last=mid;
    }
    return first<s.count&&s.assets[first].id==id?&s.assets[first]:nullptr;
}
inline Asset* find(Stock& s,std::uint64_t id) noexcept {
    return const_cast<Asset*>(find(static_cast<const Stock&>(s),id));
}
// Assigned assets follow the living holder; tile remains the handover
// location until returned. Use transient live slots, not lifetime IDs,
// for bounded uniqueness checks.
inline bool valid_custody(const Stock& s,const World& w) noexcept {
    if(!valid(s,w.tick,w.next_citizen_id))return false;
    std::array<std::bitset<live_capacity>,2> seen{};
    for(unsigned i=0;i<s.count;++i){
        const auto& a=s.assets[i];
        if(!a.holder)continue;
        const auto slot=live_slot(w,a.holder);
        if(slot<2||slot>=live_capacity)return false;
        const auto& c=w.descendants[slot-2];
        auto& occupied=seen[unsigned(a.kind)-1];
        if(!c.health||!valid_military_service(c,w.tick)||
           c.military_service.status!=service::Status::active||
           c.military_service.organization!=a.organization||
           a.assigned<c.military_service.enlisted||occupied[slot])return false;
        occupied.set(slot);
    }
    return true;
}
// One shared condition debit for ordinary duty and deployment. The
// caller has already qualified custody and reserved the paid action.
inline void spend_condition(Stock& s,Asset& asset,unsigned wear) noexcept {
    if(wear<asset.condition){
        asset.condition=static_cast<std::uint16_t>(asset.condition-wear);
        return;
    }
    const auto index=static_cast<unsigned>(&asset-s.assets.data());
    if(asset.kind==Kind::protective)++s.retired_protective;
    for(unsigned i=index+1;i<s.count;++i)s.assets[i-1]=s.assets[i];
    s.assets[--s.count]={};++s.retired;
}
inline bool has_kind(const Stock& s,std::uint64_t holder,Kind kind) noexcept {
    if(!holder||s.count>capacity)return false;
    for(unsigned i=0;i<s.count;++i)
        if(s.assets[i].holder==holder&&s.assets[i].kind==kind)return true;
    return false;
}
}
