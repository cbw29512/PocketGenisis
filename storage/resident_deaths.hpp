#pragma once
#include "../core/population.hpp"
#include <algorithm>

namespace genesis::storage {
// The resident archive is ordered by death time, not identity. A fixed
// array of small slot indices lets us detect duplicate identities and
// resolve ancestors without a quadratic scan or copying death records.
// Scratch size depends on resident capacity, never total lifetime history.
class ResidentDeaths {
    static_assert(history_capacity<65536);
    std::array<std::uint16_t,history_capacity> slots_{};
    std::size_t count_{};
public:
    bool build(const World& w) noexcept {
        count_=0;
        if(w.archive_count>history_capacity)return false;
        count_=w.archive_count;
        for(std::size_t i=0;i<count_;++i)slots_[i]=static_cast<std::uint16_t>(i);
        std::sort(slots_.begin(),slots_.begin()+count_,[&](auto a,auto b) noexcept {
            return w.archive[a].citizen.id<w.archive[b].citizen.id;
        });
        for(std::size_t i=1;i<count_;++i)
            if(w.archive[slots_[i-1]].citizen.id==w.archive[slots_[i]].citizen.id)
                return false;
        return true;
    }
    const DeathRecord* find(const World& w,std::uint64_t id) const noexcept {
        const auto end=slots_.begin()+count_;
        const auto it=std::lower_bound(slots_.begin(),end,id,
            [&](std::uint16_t slot,std::uint64_t key) noexcept {
                return w.archive[slot].citizen.id<key;
            });
        return it!=end&&w.archive[*it].citizen.id==id?&w.archive[*it]:nullptr;
    }
};
}
