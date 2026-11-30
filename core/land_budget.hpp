#pragma once
#include <array>
#include <cstdint>

namespace genesis::land_budget {
// Approved map scale, independent of screen resolution or citizen size.
inline constexpr std::uint32_t cell_side_m=1000;
inline constexpr std::uint32_t cell_area_m2=cell_side_m*cell_side_m;
enum class Use : std::uint8_t { structure, agriculture, transport, other, count };

// Candidate area accounting for one developed tile. No world-wide allocation.
// Free area is derived; water, steep terrain and other unsuitable ground
// are excluded from usable_area by the future physical surface adapter.
// This is an area budget, not a spatial packing or ownership model.
class Budget {
    std::uint32_t usable_{};
    std::array<std::uint32_t,static_cast<unsigned>(Use::count)> used_{};
    static constexpr bool known(Use u) noexcept {
        return static_cast<unsigned>(u)<static_cast<unsigned>(Use::count);
    }
public:
    constexpr std::uint32_t usable() const noexcept {return usable_;}
    constexpr std::uint32_t occupied() const noexcept {
        std::uint32_t result=0;
        for(auto area:used_)result+=area;
        return result;
    }
    constexpr std::uint32_t free() const noexcept {return usable_-occupied();}
    constexpr std::uint32_t area(Use u) const noexcept {
        return known(u)?used_[static_cast<unsigned>(u)]:0;
    }
    // Refuse implicit deletion of existing structures or allocations.
    // Disasters must resolve actual affected assets before reducing usable land.
    constexpr bool set_usable(std::uint32_t area) noexcept {
        if(area>cell_area_m2||area<occupied())return false;
        usable_=area;return true;
    }
    constexpr bool reserve(Use u,std::uint32_t area) noexcept {
        if(!known(u)||!area||area>free())return false;
        used_[static_cast<unsigned>(u)]+=area;return true;
    }
    constexpr bool release(Use u,std::uint32_t area) noexcept {
        if(!known(u)||!area||area>this->area(u))return false;
        used_[static_cast<unsigned>(u)]-=area;return true;
    }
    constexpr bool transfer(Use from,Use to,std::uint32_t area) noexcept {
        if(!known(from)||!known(to)||from==to||!area||area>this->area(from))return false;
        used_[static_cast<unsigned>(from)]-=area;
        used_[static_cast<unsigned>(to)]+=area;return true;
    }
};
static_assert(sizeof(Budget)==20,"Bounded compact land accounting candidate");
}
