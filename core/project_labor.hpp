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
    bool open_{true};
public:
    Scope() noexcept {active=&claims_;}
    Scope(const Scope&)=delete;
    Scope& operator=(const Scope&)=delete;
    ~Scope(){if(open_)active=prior_;}
    // The economic phase can end before late hazards compact the roster.
    // Closing an outer scope while a nested owner is active is invalid.
    bool close() noexcept {
        if(!open_||active!=&claims_)return false;
        active=prior_;open_=false;return true;
    }
    void reserve(const World& w,std::uint64_t id) noexcept {
        if(!id)return;
        const auto slot=live_slot(w,id);
        if(slot<live_capacity)claims_.reserved.set(slot);
    }
};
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
