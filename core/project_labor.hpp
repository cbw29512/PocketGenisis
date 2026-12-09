#pragma once
#include "live_population_lookup.hpp"
#include <bitset>

namespace genesis::project_labor {
// Late economic phase: ordinary mortality is complete, and late hazards
// have not compacted the population. No persistent second labor owner.
inline constexpr unsigned version=1;
struct Claims {std::bitset<live_capacity> reserved,used;};
inline Claims* active=nullptr;
class Scope {
    Claims claims_{};
    Claims* prior_{active};
public:
    Scope() noexcept {active=&claims_;}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){active=prior_;}
    void reserve(const World& w,std::uint64_t id) noexcept {
        if(!id)return;
        const auto slot=live_slot(w,id);
        if(slot<live_capacity)claims_.reserved.set(slot);
    }
};
inline bool blocked(const World& w,std::uint64_t id) noexcept {
    if(!active)return false;
    const auto slot=live_slot(w,id);
    return slot<live_capacity&&(active->reserved[slot]||active->used[slot]);
}
inline void used(const World& w,std::uint64_t id) noexcept {
    if(!active)return;
    const auto slot=live_slot(w,id);
    if(slot<live_capacity)active->used.set(slot);
}
}
