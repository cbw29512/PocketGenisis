#pragma once
#include "care.hpp"
#include "local_conflict.hpp"
#include <array>

namespace genesis::local_conflict::observation {
// A pre-action claim projection, not an actual encounter or water debit.
// Needs are projected using the same accrual function as survival, on
// temporary Citizens. Care-assigned adults are conservatively excluded.
inline constexpr std::uint64_t version=1,interval=600;
struct Pulse {
    std::uint64_t tick{};
    std::size_t eligible{},contested_tiles{},contested_claimants{};
    std::size_t late_pairs{},late_claimants{};
    bool completed{};
};
inline Pulse* active=nullptr;
inline bool capture(World& w,const CareRequests& requests,
                    const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX)return false;
    const auto due=w.tick+1;
    if(due%interval)return true;
    if(!active||active->tick||!sanctuary||!founder_policy::valid(*sanctuary)||
       w.descendant_count>w.descendants.size())return false;
    static_assert(descendant_capacity<=UINT16_MAX);
    std::array<std::uint16_t,std::size_t(width)*height> counts{};
    Pulse result{};result.tick=due;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& original=w.descendants[i];
        if(requests[i+2]||life_stage(original,w.tick)<LifeStage::adult)continue;
        auto projected=original;
        accrue_needs(w,projected);
        Resource resource{};
        if(!claim(w,projected,resource,sanctuary)||resource!=Resource::water)continue;
        ++result.eligible;
        const auto tile=std::size_t(projected.y)*width+projected.x;
        const auto n=++counts[tile];
        if(n==2){++result.contested_tiles;result.contested_claimants+=2;}
        else if(n>2)++result.contested_claimants;
    }
    *active=result;
    return true;
}
}
