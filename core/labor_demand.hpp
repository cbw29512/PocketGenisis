#pragma once
#include "career_policy.hpp"

namespace genesis::labor_demand {
// Common bounded measurement window. Samples count actual required and
// assigned labor capacity in the same units at consecutive simulation ticks.
// A blocked facility is not a permanent closure. Caller must distinguish
// current career availability from this measured work demand.
inline constexpr unsigned max_sample_capacity=4096,max_window_ticks=43200;
struct Window {
    std::uint64_t last_tick{};
    std::uint32_t samples{},length{};
    career::LaborDemand total{};
};
inline bool begin(Window& w,unsigned length) noexcept {
    if(!length||length>max_window_ticks||(w.samples&&w.samples!=w.length))return false;
    w={};w.length=length;return true;
}
inline bool observe(Window& w,std::uint64_t tick,career::LaborDemand sample) noexcept {
    if(!w.length||w.length>max_window_ticks||w.samples>=w.length||!tick||
       (w.samples&&(w.last_tick==UINT64_MAX||tick!=w.last_tick+1))||
       sample.required>max_sample_capacity||sample.staffed>max_sample_capacity)return false;
    // Maximum totals fit uint32: 4096*43200. No partial mutation on rejection.
    w.total.required+=sample.required;w.total.staffed+=sample.staffed;
    ++w.samples;w.last_tick=tick;return true;
}
inline bool completed(const Window& w,career::LaborDemand& out) noexcept {
    out={};
    if(!w.length||w.samples!=w.length)return false;
    out=w.total;return true;
}
// Recheck live comparable staffing units at actual admission, not the
// annual review snapshot. This is a guard, not an assignment authority;
// caller must serialize and commit actual membership/capacity together.
inline bool can_transfer(career::LaborDemand source,career::LaborDemand target,
                         unsigned release,unsigned incoming,bool qualified) noexcept {
    return qualified&&release&&incoming&&source.staffed>=source.required&&
        release<=source.staffed-source.required&&target.required>target.staffed&&
        incoming<=target.required-target.staffed;
}
}
