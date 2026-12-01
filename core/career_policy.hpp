#pragma once
#include "rng.hpp"
#include <algorithm>

namespace genesis::career {
// Host-candidate policy only. No additional Citizen/skill state, no
// implicit knowledge or vacancy creation. The caller derives context
// from real local facilities, work exposure, capabilities and needs.
enum class Rank : std::uint8_t { apprentice,qualified,experienced,master };
enum class Pressure : std::uint8_t { stable,declining,shortage,obsolete };
enum class Decision : std::uint8_t { none,retain,enter_workforce,reconsider,seek_work,retire,seek_support };
struct ReviewStamp {std::uint64_t last_age{};};
struct Context {
    Pressure pressure{Pressure::stable};
    unsigned primary_score{50}; // Existing effective Capability, not a new stat.
    bool current_available{true},alternative_available{},retired{},support_available{};
    bool early_withdrawal_eligible{};
    unsigned retirement_chance_bps{}; // Caller derives from actual health/age/support.
};
inline constexpr unsigned scale=10000;
inline constexpr unsigned voluntary_baseline=10; // 0.1% annually
inline constexpr Rank rank(std::uint64_t earned_milli_fte_years) noexcept {
    return earned_milli_fte_years>=20000?Rank::master:
           earned_milli_fte_years>=10000?Rank::experienced:
           earned_milli_fte_years>=5000?Rank::qualified:Rank::apprentice;
}
// A neutral qualified worker is 100%. This is a rate of labor, not
// permission to generate extra output without consuming material.
inline bool productivity_bps(Rank r,unsigned effective_score,unsigned& out) noexcept {
    out=0;
    if(effective_score>100||unsigned(r)>unsigned(Rank::master))return false;
    constexpr int base[]={5000,10000,12500,15000};
    out=unsigned(base[unsigned(r)]+(int(effective_score)-50)*50);
    return true;
}
inline bool valid(const Context& c) noexcept {
    return unsigned(c.pressure)<=unsigned(Pressure::obsolete)&&
        c.primary_score<=100&&c.retirement_chance_bps<=scale;
}
inline unsigned consideration_bps(const Context& c) noexcept {
    if(!valid(c)||!c.alternative_available||c.retired||!c.current_available)return 0;
    // Provisional scenario anchors; no era, discovery count or global
    // technology flag can raise the probability on its own.
    switch(c.pressure){
        case Pressure::declining:return 200;
        case Pressure::shortage:return 500;
        case Pressure::obsolete:return 2000;
        default:return c.primary_score<20?50:voluntary_baseline;
    }
}
inline bool draw(std::uint64_t seed,std::uint64_t id,std::uint64_t age,
                 std::uint64_t domain,unsigned bps) noexcept {
    if(!bps||bps>scale)return false;
    if(bps==scale)return true;
    // Domain separation and stable per-person age: no shared RNG mutation.
    Rng source{seed^domain};
    Rng individual{source.next()^id};
    Rng annual{individual.next()^age};
    std::uint32_t roll{};return annual.bounded(scale,roll)&&roll<bps;
}
// Explicit emergency path does not perform an annual roll or stamp.
// A lost role is not permission to claim an alternative which is absent.
inline Decision displacement(const Context& c) noexcept {
    if(!valid(c))return Decision::none;
    if(c.retired)return c.support_available?Decision::none:
        (c.alternative_available?Decision::seek_work:Decision::seek_support);
    return !c.current_available?Decision::seek_work:Decision::none;
}
// The current authoritative calendar and birth tick are passed by caller.
// Review only on a birthday, exactly once, including age-18 workforce
// entry. Caller must commit decision and stamp atomically when integrated.
inline Decision review(std::uint64_t seed,std::uint64_t id,std::uint64_t birth,
        std::uint64_t tick,std::uint64_t year,ReviewStamp& stamp,const Context& c,
        unsigned retirement_start=55) noexcept {
    if(id<3||!year||tick<birth||!valid(c)||retirement_start<18)return Decision::none;
    const auto elapsed=tick-birth,age=elapsed/year;
    if(age<18||elapsed%year||stamp.last_age>=age)return Decision::none;
    stamp.last_age=age;
    if(age==18)return Decision::enter_workforce;
    const auto displaced=displacement(c);
    if(displaced!=Decision::none)return displaced;
    if(c.retired)return Decision::retain;
    if(c.support_available&&(age>=retirement_start||c.early_withdrawal_eligible)&&
       draw(seed,id,age,UINT64_C(0x4341524554495245),c.retirement_chance_bps))
        return Decision::retire;
    return draw(seed,id,age,UINT64_C(0x4341524545523031),consideration_bps(c))?
        Decision::reconsider:Decision::retain;
}
}
