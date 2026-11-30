#pragma once
#include "discovery.hpp"
#include "technology_knowledge.hpp"

namespace genesis::discovery {
// Only convert a mask from the SAME source profile. Legacy formats do not
// encode arbitrary cross-profile ordinals; a future migration must verify
// the source schema and rules before calling this adapter.
template<std::size_t Capacity>
bool import_legacy(Mask mask,knowledge::Book<Capacity>& out) noexcept {
    if(mask & ~legacy_mask_all) return false;
    knowledge::Book<Capacity> candidate;
    for(unsigned i=0;i<tech_count;++i)
        if(knows(mask,static_cast<Tech>(i)) &&
           candidate.insert(stable_id(static_cast<Tech>(i)))!=knowledge::Insert::added)
            return false;
    out=candidate;
    return true;
}
template<std::size_t Capacity>
bool export_legacy(const knowledge::Book<Capacity>& book,Mask& out) noexcept {
    Mask candidate{};
    for(auto id:book) {
        bool found=false;
        for(unsigned i=0;i<tech_count;++i) {
            const auto tech=static_cast<Tech>(i);
            if(stable_id(tech)==id) {
                candidate|=tech_bit(tech);
                found=true;
                break;
            }
        }
        if(!found) return false;
    }
    out=candidate;
    return true;
}
} // namespace genesis::discovery
