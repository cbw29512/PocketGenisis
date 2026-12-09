#pragma once
#include "probability.hpp"
#include <array>
#include <cstdint>
#include <limits>

namespace genesis::storage::batches {
// Existing food units are edible portions, not mass. Independent
// deadlines prevent new food from resetting the age of older stock.
inline constexpr unsigned slots=64;
inline constexpr std::uint64_t fresh_life=240,drying_time=60,dried_life=3600;
// Whole ticks, rounded down once after applying the retained-level benefit.
inline constexpr unsigned storage_preservation_version=2;
constexpr std::uint64_t improved_fresh_life(unsigned level) noexcept {
    return fresh_life+fresh_life*probability::ordinary_level_v2(level).benefit/probability::full;
}
// The unified profile follows the ordinary 10 bp per retained level
// contract. Do not silently select the isolated 100 bp experiment.
inline constexpr unsigned unified_preservation_version=1;
constexpr std::uint64_t unified_fresh_life(unsigned level) noexcept {
    return fresh_life+fresh_life*probability::ordinary_level(level).benefit/probability::full;
}
struct Ledger {
    std::array<std::uint64_t,slots> expiry{};
    unsigned count{};
};
inline bool valid(const Ledger& l) noexcept {
    if(l.count>slots)return false;
    for(unsigned i=0;i<slots;++i){
        if(i<l.count){
            if(!l.expiry[i]||(i&&l.expiry[i]<l.expiry[i-1]))return false;
        }else if(l.expiry[i])return false;
    }
    return true;
}
inline bool add(Ledger& l,std::uint64_t deadline) noexcept {
    if(l.count>=slots||!deadline)return false;
    unsigned i=l.count++;
    while(i&&l.expiry[i-1]>deadline){
        l.expiry[i]=l.expiry[i-1];--i;
    }
    l.expiry[i]=deadline;return true;
}
inline bool take(Ledger& l) noexcept {
    if(!l.count)return false;
    for(unsigned i=1;i<l.count;++i)l.expiry[i-1]=l.expiry[i];
    l.expiry[--l.count]=0;return true;
}
inline unsigned expire(Ledger& l,std::uint64_t tick) noexcept {
    // Deadlines are sorted. Drop the expired prefix with one compaction,
    // not one full array shift per expired portion.
    unsigned n=0;
    while(n<l.count&&l.expiry[n]<=tick)++n;
    if(!n)return 0;
    for(unsigned i=n;i<l.count;++i)l.expiry[i-n]=l.expiry[i];
    for(unsigned i=l.count-n;i<l.count;++i)l.expiry[i]=0;
    l.count-=n;return n;
}
inline bool room_in_time(std::uint64_t tick,std::uint64_t duration) noexcept {
    return tick<=std::numeric_limits<std::uint64_t>::max()-duration;
}
}
