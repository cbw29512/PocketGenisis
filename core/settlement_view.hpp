#pragma once
#include "world.hpp"
#include "land_budget.hpp"
#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace genesis::settlement_view {
// Pure observer projection. The caller supplies authoritative membership,
// sorted by tile ID. No allocation, world writes, RNG or invented ownership.
struct Footprint {
    std::uint16_t tiles{},min_x{},min_y{},max_x{},max_y{};
    constexpr std::uint64_t mapped_area_m2() const noexcept {
        return std::uint64_t(tiles)*land_budget::cell_area_m2;
    }
    constexpr unsigned span_x() const noexcept {return tiles?max_x-min_x+1u:0u;}
    constexpr unsigned span_y() const noexcept {return tiles?max_y-min_y+1u:0u;}
};
inline bool summarize(const std::uint16_t* ids,std::size_t count,Footprint& out) noexcept {
    constexpr auto total=std::size_t(width)*height;
    if(count>total||(count&&!ids))return false;
    Footprint result{};
    if(count){
        result.min_x=width;result.min_y=height;
        for(std::size_t i=0;i<count;++i){
            // Reject duplicates and unsorted input rather than double-count land.
            if(ids[i]>=total||(i&&ids[i]<=ids[i-1]))return false;
            const auto x=static_cast<std::uint16_t>(ids[i]%width);
            const auto y=static_cast<std::uint16_t>(ids[i]/width);
            result.min_x=std::min(result.min_x,x);result.max_x=std::max(result.max_x,x);
            result.min_y=std::min(result.min_y,y);result.max_y=std::max(result.max_y,y);
        }
        result.tiles=static_cast<std::uint16_t>(count);
    }
    out=result;return true;
}
}
