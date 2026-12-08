#pragma once
#include "care.hpp"
#include "local_conflict.hpp"
#include <array>

namespace genesis::local_conflict::observation {
// A pre-action claim projection, not an actual encounter or water debit.
// Needs are projected using the same accrual function as survival, on
// temporary Citizens. Care-assigned adults are conservatively excluded.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline constexpr std::uint64_t version=2,interval=600,resource_groups=2;
#else
inline constexpr std::uint64_t version=1,interval=600,resource_groups=1;
#endif
struct Pulse {
    std::uint64_t tick{};
    std::size_t eligible{},contested_tiles{},contested_claimants{};
    std::size_t late_pairs{},late_claimants{};
    bool completed{};
};
// Each counted group must have at least two participants. Zero groups
// cannot have positive contested claimants. Water admits at most one
// group per map tile; pre- and late populations are measured separately.
inline constexpr bool valid_counts(const Pulse& p) noexcept {
    constexpr auto tiles=std::size_t(width)*height*resource_groups;
    return p.eligible<=descendant_capacity&&
        p.contested_claimants<=p.eligible&&p.contested_tiles<=tiles&&
        p.contested_tiles<=p.contested_claimants/2&&
        bool(p.contested_tiles)==bool(p.contested_claimants)&&
        p.late_claimants<=descendant_capacity&&p.late_pairs<=tiles&&
        p.late_pairs<=p.late_claimants/2&&bool(p.late_pairs)==bool(p.late_claimants);
}
// Need accrual changes only the projected Citizen's needs and action.
// Reject invariant impossibilities before copying or evaluating climate.
inline bool projected_water_claim(World& w,const Citizen& original,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(original.x>=width||original.y>=height)return false;
    const auto tile=std::size_t(original.y)*width+original.x;
    if(w.tiles[tile].water!=1||!resource_accessible(w,tile)||
       has_portion(original,true,w.tick))return false;
    auto projected=original;
    accrue_needs(w,projected);
    Resource resource{};
    return claim(w,projected,resource,sanctuary)&&resource==Resource::water;
}
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
inline bool projected_claim(World& w,const Citizen& original,Resource& resource,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(original.x>=width||original.y>=height)return false;
    const auto tile=std::size_t(original.y)*width+original.x;
    if((w.tiles[tile].water!=1&&w.tiles[tile].food!=1)||!resource_accessible(w,tile))return false;
    auto projected=original;
    accrue_needs(w,projected);
    return claim(w,projected,resource,sanctuary);
}
#endif
inline Pulse* active=nullptr;
inline bool capture(World& w,const CareRequests& requests,
                    const founder_policy::Sanctuary* sanctuary) noexcept {
    if(w.tick==UINT64_MAX)return false;
    const auto due=w.tick+1;
    if(due%interval)return true;
    if(!active||active->tick||!sanctuary||!founder_policy::valid(*sanctuary)||
       w.descendant_count>w.descendants.size())return false;
    static_assert(descendant_capacity<=UINT16_MAX);
    std::array<std::uint16_t,std::size_t(width)*height*resource_groups> counts{};
    Pulse result{};result.tick=due;
    for(std::size_t i=0;i<w.descendant_count;++i){
        const auto& original=w.descendants[i];
        if(requests[i+2]||life_stage(original,w.tick)<LifeStage::adult)continue;
        const auto tile=std::size_t(original.y)*width+original.x;
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
        Resource resource{};
        if(!projected_claim(w,original,resource,sanctuary))continue;
        const auto key=tile*resource_groups+unsigned(resource);
#else
        if(!projected_water_claim(w,original,sanctuary))continue;
        const auto key=tile;
#endif
        ++result.eligible;
        const auto n=++counts[key];
        if(n==2){++result.contested_tiles;result.contested_claimants+=2;}
        else if(n>2)++result.contested_claimants;
    }
    if(!valid_counts(result))return false;
    *active=result;
    return true;
}
}
