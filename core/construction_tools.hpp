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
// At most one extra unit per five units of progress: four labor actions
// per five work units (25% higher gross throughput), excluding crafting.
// Caller already admitted an available, local, knowledgeable builder.
// Zero is a successful crafting action, never a free bonus work action.
inline unsigned work(Tool& t,std::uint16_t& stone,unsigned done,unsigned required,
                     bool knowledge) noexcept {
    if(done>=required)return 0;
    if(!knowledge||done%5!=3||required-done<2)return 1;
    if(t.remaining){--t.remaining;++t.assisted;return 2;}
    if(stone&&required-done>=7&&t.crafted<std::numeric_limits<std::uint64_t>::max()/durability){
        --stone;++t.crafted;t.remaining=durability;return 0;
    }
    return 1;
}
}
