#pragma once
#include "live_population_lookup.hpp"
#include <bitset>

namespace genesis::project_labor {
// Late economic phase: ordinary mortality is complete, and late hazards
// have not compacted the population. No persistent second labor owner.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr unsigned version=2;
#else
inline constexpr unsigned version=1;
#endif
struct Claims {std::bitset<live_capacity> reserved,used,research_intent,teaching_intent;};
inline Claims* active=nullptr;
class Scope {
    Claims claims_{};
    Claims* prior_{active};
public:
    Scope() noexcept {active=&claims_;}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=prior_;}
    void prefer(const World& w,std::uint64_t id,bool teaching) noexcept {
        const auto slot=live_slot(w,id);
        if(slot<live_capacity)(teaching?claims_.teaching_intent:claims_.research_intent).set(slot);
    }
    void reserve(const World& w,std::uint64_t id) noexcept {
        if(!id)return;
        const auto slot=live_slot(w,id);
        if(slot<live_capacity)claims_.reserved.set(slot);
    }
};
inline bool prefers(const World& w,std::uint64_t id,bool teaching) noexcept {
    const auto slot=live_slot(w,id);
    return active&&slot<live_capacity&&
        (teaching?active->teaching_intent:active->research_intent)[slot];
}
inline bool blocked(const World& w,std::uint64_t id) noexcept {
    const auto slot=live_slot(w,id);
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
    if(slot>=2&&slot<live_capacity&&!civilian_work_available(w.descendants[slot-2],w.tick))
        return true;
#endif
    return active&&slot<live_capacity&&(active->reserved[slot]||active->used[slot]);
}
inline void used(const World& w,std::uint64_t id) noexcept {
    if(!active)return;
    const auto slot=live_slot(w,id);
    if(slot<live_capacity)active->used.set(slot);
}
}
