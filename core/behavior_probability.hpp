#pragma once
#include <cstddef>
#include <cstdint>
namespace genesis::behavior {
// Candidate only: caller owns persistent traits, eligibility, RNG and effects.
// All rates use basis points; weights are relative, not independent chances.
inline constexpr unsigned scale=10000, max_options=32;
struct Option {
    bool eligible{};
    unsigned base_weight{}, motivation_pct{}, urgency_pct{}, success_bp{};
};
struct Choice { bool valid{}, selected{}; std::size_t index{}; };
enum class Outcome { invalid, failure, success };
inline bool valid(const Option& o) noexcept {
    return o.base_weight<=scale&&o.motivation_pct<=200&&
           o.urgency_pct<=200&&o.success_bp<=scale;
}
inline std::uint64_t weight(const Option& o) noexcept {
    // Preserve fractional relative weights without truncating rare actions.
    return o.eligible?std::uint64_t(o.base_weight)*o.motivation_pct*o.urgency_pct:0;
}
inline std::uint64_t total(const Option* options,std::size_t n) noexcept {
    if(!options||!n||n>max_options)return 0;
    std::uint64_t sum=0;
    for(std::size_t i=0;i<n;++i){
        if(!valid(options[i]))return 0;
        sum+=weight(options[i]);
    }
    return sum;
}
// Caller supplies an unbiased bounded draw in [0,total). Include an idle
// option if abstaining is possible; never select an ineligible action.
inline Choice choose(const Option* options,std::size_t n,std::uint64_t draw) noexcept {
    if(!options||!n||n>max_options)return {};
    for(std::size_t i=0;i<n;++i)if(!valid(options[i]))return {};
    const auto sum=total(options,n);
    if(!sum)return {draw==0,false,0};
    if(draw>=sum)return {};
    for(std::size_t i=0;i<n;++i){
        const auto w=weight(options[i]);
        if(draw<w)return {true,true,i};
        draw-=w;
    }
    return {};
}
// Independent outcome draw, taken only after selection and completed effort.
// Motivation does not enter resolution; caller derives success from skill,
// conditions and evidence. 100% is allowed for explicitly certain actions.
inline Outcome resolve(const Option& o,unsigned draw) noexcept {
    if(!valid(o)||!o.eligible||!weight(o)||draw>=scale)return Outcome::invalid;
    return draw<o.success_bp?Outcome::success:Outcome::failure;
}
}
