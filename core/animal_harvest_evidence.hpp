#pragma once
#include "wildlife_breeding.hpp"

namespace genesis::harvest {
// Evidence only: this is an actual removed animal, not a hide inventory.
// No hide quantity, probability, or new material is inferred by the sink.
enum class Source : std::uint8_t { wild,managed };
struct Receipt {
    std::uint64_t tick{},actor{};
    std::size_t tile{};
    wildlife::Species species{wildlife::species_count};
    Source source{};
    unsigned animals_before{},animals_after{},meat_added{};
};
using Sink=void(*)(void*,const Receipt&) noexcept;
inline Sink sink=nullptr;
inline void* context=nullptr;
inline constexpr unsigned evidence_version=1;
inline void record(const Receipt& r) noexcept {
    if(sink)sink(context,r);
}
}
