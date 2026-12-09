#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military recruitment assessment belongs to the unified laboratory profile"
#endif
#include "polity_membership.hpp"
#include "portable_supplies.hpp"
#include "project_labor.hpp"

namespace genesis::military::recruitment {
// Derived, bounded assessment only. An eligible local resident is not
// an enlisted soldier. No RNG, equipment grant, service or new population.
inline constexpr unsigned version=1;
struct Policy {
    unsigned minimum_health{},minimum_strength{},minimum_inclination{};
};
constexpr bool valid(const Policy& p) noexcept {
    return p.minimum_health&&p.minimum_health<=100&&
        p.minimum_strength&&p.minimum_strength<=100&&
        p.minimum_inclination&&p.minimum_inclination<=100;
}
struct Candidate {
    std::uint64_t actor{},organization{},chair{},term{};
    unsigned strength{},inclination{},occupation{};
    bool ration_ready{};
};
// Use live authority, not a historical council identity. Membership from
// a staffed food workplace is intentionally excluded until an actual
// civilian replacement transaction can preserve the essential position.
template<class Farms>
inline Candidate assess(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const Citizen& c,unsigned office,const Policy& p,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!valid(p)||!w.tick||office>=construction::store_count||
       !sanctuary||!founder_policy::valid(*sanctuary)||
       c.id<3||live_citizen(w,c.id)!=&c||c.birth_tick>w.tick||
       c.health<p.minimum_health||c.health>100||
       biological_age_years(c,w.tick)<18||c.action!=Action::idle||
       c.x>=width||c.y>=height||founder_policy::contains(*sanctuary,c.x,c.y)||
       c.career_time.retired_since||!valid_career_time(c,w.tick)||
       !valid_military_service(c,w.tick)||!civilian_work_available(c,w.tick)||
       c.military_service.status==service::Status::deceased||
       c.military_service.ended>=w.tick||c.career_time.last_tick>=w.tick||
       project_labor::blocked(w,c.id)||
       !valid_inclination(c.id,c.combat_inclination))return {};
    const auto& council=food_council::at(farms,office);
    const auto* chair=live_citizen(w,council.chair);
    if(!chair||chair->id==c.id||!polity::current_authority(w,knowledge,sites,
                    farms,homes,*chair,council.store,sanctuary))return {};
    const auto affiliation=polity::membership(w,sites,farms,homes,c);
    if(affiliation.polity!=council.store||affiliation.source!=polity::Source::residence)return {};
    // A standing civilian appointment is not spare labor. This first
    // conservative gate does not displace occupations or infer replacements.
    if(c.career_time.occupation)return {};
    const auto strength=effective_score(c,c.strength,w.tick,Capability::strength);
    if(strength<p.minimum_strength||c.combat_inclination<p.minimum_inclination)return {};
    return {c.id,council.store,chair->id,council.since,strength,
            c.combat_inclination,c.career_time.occupation,portable::ration_ready(c,w.tick)};
}
inline bool preferred(const Candidate& a,const Candidate& b) noexcept {
    if(!a.actor)return false;
    if(!b.actor)return true;
    if(a.strength!=b.strength)return a.strength>b.strength;
    if(a.inclination!=b.inclination)return a.inclination>b.inclination;
    return a.actor<b.actor;
}
// Actual bounded membership census; deterministic strongest-first order.
// Readiness is exposed separately, not treated as consent or equipment.
template<class Farms>
inline Candidate strongest(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        unsigned office,const Policy& p,const founder_policy::Sanctuary* sanctuary) noexcept {
    Candidate best{};
    for(const auto& member:polity::census(w,sites,farms,homes)){
        if(!member.id)break;
        const auto* c=live_citizen(w,member.id);
        if(!c)continue;
        const auto next=assess(w,knowledge,sites,farms,homes,*c,office,p,sanctuary);
        if(preferred(next,best))best=next;
    }
    return best;
}
}
