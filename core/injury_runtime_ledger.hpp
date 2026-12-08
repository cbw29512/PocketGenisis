#pragma once
#include "injury_episode_ledger.hpp"
#include <algorithm>
#include <type_traits>
#include <utility>
#include <vector>

namespace genesis::injury::runtime {
// The authoritative host record stores only actual episodes. The fixed
// ledger is a bounded transaction scratchpad, not resident patient storage.
inline constexpr std::size_t wound_capacity=99;
using TransactionLedger=WoundLedger<wound_capacity>;
struct Ledger {
    std::uint64_t pixel{},last_tick{},last_event{};
    std::vector<RecoveryEpisode> active;
};
static_assert(std::is_nothrow_move_constructible_v<Ledger>&&
              std::is_nothrow_move_assignable_v<Ledger>,
              "patient insertion must not allocate after evidence");
static_assert(std::is_nothrow_default_constructible_v<RecoveryEpisode>&&
              std::is_nothrow_copy_assignable_v<RecoveryEpisode>,
              "reserved episode commit must not throw");
inline bool wound_total(const Ledger& l,unsigned health,unsigned& total) noexcept {
    return injury::wound_total_fields(l.pixel,l.last_tick,l.last_event,
        l.active.data(),l.active.size(),wound_capacity,health,total);
}
inline bool healing_ceiling(const Ledger& l,unsigned health,unsigned& ceiling) noexcept {
    ceiling=0;unsigned wounds{};
    if(!wound_total(l,health,wounds))return false;
    ceiling=100-wounds;return true;
}
// Call only after validation, or for an empty freshly created ledger.
inline TransactionLedger stage(const Ledger& l) noexcept {
    TransactionLedger result{};
    result.pixel=l.pixel;result.last_tick=l.last_tick;result.last_event=l.last_event;
    result.count=l.active.size();
    if(result.count<=wound_capacity)
        std::copy(l.active.begin(),l.active.end(),result.active.begin());
    return result;
}
// Reserve before evidence. Failed allocation leaves logical state intact.
inline bool reserve_commit(Ledger& l,std::size_t count) noexcept {
    if(count>wound_capacity)return false;
    if(count<=l.active.capacity())return true;
    const auto growth=std::min(wound_capacity,std::max(count,l.active.capacity()*2));
    try{l.active.reserve(growth);return true;}catch(...){return false;}
}
// Caller guarantees reserved capacity or a shrinking commit. Recovered
// patients retain the chronology watermark, not unused episode storage.
inline void commit_reserved(Ledger& l,const TransactionLedger& staged) noexcept {
    l.pixel=staged.pixel;l.last_tick=staged.last_tick;l.last_event=staged.last_event;
    if(!staged.count){std::vector<RecoveryEpisode>{}.swap(l.active);return;}
    l.active.resize(staged.count);
    std::copy_n(staged.active.begin(),staged.count,l.active.begin());
}
}
