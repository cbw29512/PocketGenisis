#pragma once
#include "world.hpp"

namespace genesis::construction::tools {
// A stone implement is crafted during a real local work action, consumes
// a finite stone unit and wears out after eight assisted work actions.
// Provisional abstract throughput, not calibrated archaeology.
inline constexpr unsigned durability=8;
struct Tool {
    std::uint8_t remaining{};
    std::uint64_t crafted{},assisted{};
};
inline bool valid(const Tool& t) noexcept {
    return t.remaining<=durability&&
           t.crafted<=std::numeric_limits<std::uint64_t>::max()/durability&&
           t.crafted*durability>=t.assisted&&
           t.crafted*durability-t.assisted==t.remaining;
}
// Shared finite implement operations for construction and material work.
inline bool craft(std::uint8_t& remaining,std::uint64_t& crafted,std::uint16_t& stone) noexcept {
    if(remaining||!stone||crafted>=UINT64_MAX/durability)return false;
    --stone;++crafted;remaining=durability;return true;
}
inline bool use(std::uint8_t& remaining,std::uint64_t& assisted) noexcept {
    if(!remaining||remaining>durability||assisted==UINT64_MAX)return false;
    --remaining;++assisted;return true;
}
// At most one extra unit per five units of progress: four labor actions
// per five work units (25% higher gross throughput), excluding crafting.
// Caller already admitted an available, local, knowledgeable builder.
// Zero is a successful crafting action, never a free bonus work action.
inline unsigned work(Tool& t,std::uint16_t& stone,unsigned done,unsigned required,
                     bool knowledge) noexcept {
    if(done>=required)return 0;
    if(!knowledge||done%5!=3||required-done<2)return 1;
    if(use(t.remaining,t.assisted))return 2;
    if(required-done>=7&&craft(t.remaining,t.crafted,stone))return 0;
    return 1;
}
}
