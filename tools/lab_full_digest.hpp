#pragma once
#include "lab_full_profile.hpp"
#include "../storage/lab_full_checkpoint.hpp"
#include <cstdint>

namespace genesis::lab::full_engine {
// Fingerprint the exact versioned persistent state, not a hand-picked subset.
// The golden horizon therefore stays aligned with save/restart coverage.
inline std::uint64_t world_digest(const integrated::State& state) noexcept {
    try {
        const auto bytes=storage::lab_full_checkpoint::encode(state);
        std::uint64_t hash=UINT64_C(14695981039346656037);
        for(const auto byte:bytes){
            hash^=byte;
            hash*=UINT64_C(1099511628211);
        }
        return hash;
    }catch(...){
        return 0;
    }
}
}
