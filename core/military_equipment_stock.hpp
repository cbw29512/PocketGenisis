#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Finished military equipment belongs to the unified laboratory profile"
#endif
#include "world.hpp"
#include <array>
#include <cstdint>

namespace genesis::military::equipment {
// Finished stock, not knowledge, recruits or a second population.
// Only the primitive and protective stock classes are admitted here;
// mounts, vehicles and other assets require their actual specialist owners.
inline constexpr unsigned version=1,capacity=unsigned(descendant_capacity);
static_assert(capacity<=UINT16_MAX);
enum class Kind : std::uint8_t { primitive=1,protective=2 };
struct Asset {
    std::uint64_t id{},organization{},producer{},completed{};
    std::uint16_t tile{},condition{},initial_condition{};
    Kind kind{};
};
struct Stock {
    std::array<Asset,capacity> assets{};
    std::uint16_t count{};
    std::uint64_t produced{},retired{};
};
inline constexpr std::size_t wire_limit=18+capacity*(4*8+3*2+1);
inline bool valid_kind(Kind k) noexcept {
    return k==Kind::primitive||k==Kind::protective;
}
inline bool valid(const Stock& s,std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(s.count>capacity||s.retired>s.produced||
       s.produced-s.retired!=s.count)return false;
    std::uint64_t prior=0,previous_tick=0;
    for(unsigned i=0;i<s.count;++i){
        const auto& a=s.assets[i];
        if(a.id<=prior||a.id>s.produced||!a.organization||
           a.organization>a.completed||a.producer<3||a.producer>=next_id||
           !a.completed||a.completed>tick||a.completed<previous_tick||
           a.tile>=unsigned(width)*height||!valid_kind(a.kind)||
           !a.initial_condition||!a.condition||a.condition>a.initial_condition)
            return false;
        prior=a.id;previous_tick=a.completed;
    }
    return true;
}
// Stage the entire finished record before invoking a paid producer.
// A failed callback must not mutate stock or spend resources. The future
// actual producer owns the local retained knowledge, facility, input and
// paid labor transaction; this boundary supplies no recipes or defaults.
// Not called by the runtime scheduler until that producer is qualified.
template<class Commit>
inline bool complete(Stock& s,const World& w,std::uint64_t organization,
        const Citizen& worker,Kind kind,unsigned initial_condition,
        const Commit& paid_production) noexcept {
    static_assert(noexcept(paid_production()),"equipment producer must not throw");
    if(!valid(s,w.tick,w.next_citizen_id)||s.count==capacity||
       s.produced==UINT64_MAX||!w.tick||!organization||organization>w.tick||
       worker.id<3||worker.id>=w.next_citizen_id||!worker.health||
       live_citizen(w,worker.id)!=&worker||worker.birth_tick>w.tick||
       biological_age_years(worker,w.tick)<18||worker.x>=width||worker.y>=height||
       !valid_kind(kind)||!initial_condition||initial_condition>UINT16_MAX||
       (s.count&&s.assets[s.count-1].completed>w.tick))return false;
    const Asset next{s.produced+1,organization,worker.id,w.tick,
        static_cast<std::uint16_t>(unsigned(worker.y)*width+worker.x),
        static_cast<std::uint16_t>(initial_condition),
        static_cast<std::uint16_t>(initial_condition),kind};
    if(!paid_production())return false;
    s.assets[s.count++]=next;++s.produced;
    return true;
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
}
