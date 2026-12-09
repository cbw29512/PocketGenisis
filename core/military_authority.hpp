#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military authorization belongs to the unified laboratory profile"
#endif
#include "military_recruitment.hpp"

namespace genesis::military::mandate {
// Authoritative decision transaction for a current local council, not
// implied sovereignty. No default balance: the caller supplies an
// explicitly selected probability. A failed vote is recorded too.
template<class Farms>
inline bool decide(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,const housing::State& homes,
        const Citizen& chair,unsigned office,unsigned winning_faces,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!w.tick||office>=construction::store_count||!winning_faces||winning_faces>=faces||
       !sanctuary||!founder_policy::valid(*sanctuary))return false;
    auto& council=food_council::at(farms,office);
    if(!council.chair||chair.id!=council.chair||
       !polity::current_authority(w,knowledge,sites,farms,homes,chair,council.store,sanctuary)||
       !replay(council.military,w.seed)||council.military.serial==council.formed)return false;
    auto next=council;
    next.military={council.store,council.chair,council.since,council.formed,w.tick,0,
                   council.fields,winning_faces,
                   draw(w.seed,council.store,council.chair,council.since,council.formed)};
    if(!food_council::valid(next,w.tick)||!replay(next.military,w.seed))return false;
    council=next;
    return true; // Decision committed, not necessarily approved.
}
// The current council owns the decision; the scheduler supplies only an
// explicit bounded probability and an opportunity interval. No stock
// prerequisite: authorization must be possible before local production.
struct Policy {
    std::uint64_t interval{};
    unsigned winning_faces{};
};
inline bool valid(const Policy& p) noexcept {
    return p.interval&&p.winning_faces&&p.winning_faces<faces;
}
template<class Farms>
inline unsigned schedule(const World& w,const discovery::State& knowledge,
        const construction::State& sites,Farms& farms,const housing::State& homes,
        const Policy* policy,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!policy||!valid(*policy)||!w.tick||w.tick%policy->interval||
       !sanctuary||!founder_policy::valid(*sanctuary))return 0;
    unsigned decisions=0;
    for(unsigned office=0;office<construction::store_count;++office){
        const auto& council=food_council::at(farms,office);
        const auto* chair=live_citizen(w,council.chair);
        if(!chair||council.military.serial==council.formed)continue;
        if(decide(w,knowledge,sites,farms,homes,*chair,office,
                  policy->winning_faces,sanctuary))++decisions;
    }
    return decisions;
}
template<class Farms>
inline bool authorized(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const Citizen& chair,unsigned office,const founder_policy::Sanctuary* sanctuary) noexcept {
    if(office>=construction::store_count||!sanctuary||
       !founder_policy::valid(*sanctuary))return false;
    const auto& council=food_council::at(farms,office);
    const auto& b=council.military;
    return approved(b)&&b.serial==council.formed&&b.organization==council.store&&
        b.chair==chair.id&&b.chair==council.chair&&b.term==council.since&&
        b.fields==council.fields&&replay(b,w.seed)&&
        polity::current_authority(w,knowledge,sites,farms,homes,chair,b.organization,sanctuary);
}
}
