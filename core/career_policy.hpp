#pragma once
#include "rng.hpp"
#include "probability.hpp"
#include <algorithm>
#include <limits>

namespace genesis::career {
// Host-candidate policy only. No additional Citizen/skill state, no
// implicit knowledge or vacancy creation. The caller derives context
// from real local facilities, work exposure, capabilities and needs.
enum class Rank : std::uint8_t { apprentice,qualified,experienced,master };
enum class Decision : std::uint8_t { none,retain,enter_workforce,reconsider,seek_work,retire,seek_support };
struct ReviewStamp {std::uint64_t last_age{};};
// Required and staffed are comparable local labor units over a sustained
// observation window, not global population counts or discovered tech flags.
struct LaborDemand {std::uint32_t required{},staffed{};};
struct Context {
    LaborDemand current{1,1},alternative{}; // current includes this worker
    Rank current_rank{Rank::apprentice};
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
// Conservative observed-work lower bound. One full simulation year of
// credited action ticks is one equivalent year here; no assumed shift,
// employment tenure, leisure time or unobserved labor is credited.
// All existing rank thresholds are whole equivalent years, so division
// before comparison is exact at each threshold and cannot overflow.
inline constexpr unsigned paid_rank_version=1;
constexpr Rank paid_rank(std::uint64_t paid_ticks,std::uint64_t year_ticks) noexcept {
    if(!year_ticks)return Rank::apprentice;
    const auto years=paid_ticks/year_ticks;
    return rank(std::min<std::uint64_t>(years,20)*1000);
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
    return unsigned(c.current_rank)<=unsigned(Rank::master)&&
        c.primary_score<=100&&c.retirement_chance_bps<=scale&&
        (!c.current_available||c.retired||c.current.staffed>0);
}
inline unsigned fraction_bps(std::uint32_t part,std::uint32_t total) noexcept {
    return total?unsigned(std::uint64_t(part)*scale/total):0;
}
// Shared normalized shortage signal. Callers supply comparable real units
// (worker places, food portions, housing places, etc.). Never mix units,
// create a vacancy or treat a surplus as negative unsigned demand.
inline unsigned shortage_bps(std::uint32_t required,std::uint32_t supplied) noexcept {
    return supplied<required?fraction_bps(required-supplied,required):0;
}
inline unsigned consideration_bps(const Context& c) noexcept {
    if(!valid(c)||!c.alternative_available||c.retired||!c.current_available||
       c.alternative.staffed>=c.alternative.required)return 0;
    // A required worker may still explore at the small voluntary baseline,
    // but a shortage elsewhere must not drain an already understaffed role.
    if(c.current.staffed<=c.current.required)return voluntary_baseline;
    const auto release=fraction_bps(c.current.staffed-c.current.required,c.current.staffed);
    const auto vacancy=shortage_bps(c.alternative.required,c.alternative.staffed);
    const auto pressure=std::min(release,vacancy);
    // Provisional maximum annual consideration is 20% under complete
    // redundancy and unmet alternative need. Low aptitude adds at most
    // 40 basis points; experienced workers resist discretionary churn.
    const unsigned baseline=c.primary_score<20?50:voluntary_baseline;
    const unsigned raw=baseline+(2000-baseline)*pressure/scale;
    constexpr unsigned retention[]={100,85,70,50};
    return voluntary_baseline+(raw-voluntary_baseline)*retention[unsigned(c.current_rank)]/100;
}
// Personality may vary the consideration probability, never the actual
// staffing transfer constraint. The legacy neutral factor is 100%.
inline unsigned personalized_consideration_bps(const Context& c,unsigned factor) noexcept {
    if(factor<50||factor>150)return 0;
    const auto base=consideration_bps(c);
    return base?std::max(1u,std::min(scale,base*factor/100)):0;
}
inline bool draw(std::uint64_t seed,std::uint64_t id,std::uint64_t age,
                 std::uint64_t domain,unsigned bps) noexcept {
    if(!bps||bps>scale)return false;
    if(bps==scale)return true;
    // Domain separation and stable per-person age: no shared RNG mutation.
    Rng source{seed^domain};
    Rng individual{source.next()^id};
    Rng annual{individual.next()^age};
    std::uint32_t roll{};return annual.bounded(scale,roll)&&probability::succeeds_on<scale>(roll,bps);
}
// Explicit emergency path does not perform an annual roll or stamp.
// A lost role is not permission to claim an alternative which is absent.
inline Decision displacement(const Context& c) noexcept {
    if(!valid(c))return Decision::none;
    if(c.retired)return c.support_available?Decision::none:
        (c.alternative_available&&c.alternative.required>c.alternative.staffed?
            Decision::seek_work:Decision::seek_support);
    return !c.current_available?Decision::seek_work:Decision::none;
}
// The caller supplies the authoritative arrival tick and biological age offset.
// Genesis adults enter work at arrival; ordinary births have offset zero.
// Review only on a birthday, exactly once, including age-18 workforce
// entry. Caller must commit decision and stamp atomically when integrated.
inline Decision review_with_origin(std::uint64_t seed,std::uint64_t id,std::uint64_t arrival,
        unsigned initial_age,std::uint64_t tick,std::uint64_t year,ReviewStamp& stamp,const Context& c,
        unsigned retirement_start=55,unsigned reconsider_factor=100) noexcept {
    if(id<3||!year||tick<arrival||!valid(c)||retirement_start<18||
       reconsider_factor<50||reconsider_factor>150)return Decision::none;
    const auto elapsed=tick-arrival,elapsed_years=elapsed/year;
    if(elapsed_years>std::numeric_limits<std::uint64_t>::max()-initial_age)return Decision::none;
    const auto age=elapsed_years+initial_age;
    if(age<18||elapsed%year||stamp.last_age>=age)return Decision::none;
    stamp.last_age=age;
    if(age==18)return Decision::enter_workforce;
    const auto displaced=displacement(c);
    if(displaced!=Decision::none)return displaced;
    if(c.retired)return Decision::retain;
    if(c.support_available&&(age>=retirement_start||c.early_withdrawal_eligible)&&
       draw(seed,id,age,UINT64_C(0x4341524554495245),c.retirement_chance_bps))
        return Decision::retire;
    return draw(seed,id,age,UINT64_C(0x4341524545523031),personalized_consideration_bps(c,reconsider_factor))?
        Decision::reconsider:Decision::retain;
}
// Preserve the ordinary-birth interface and its original RNG domains.
inline Decision review(std::uint64_t seed,std::uint64_t id,std::uint64_t birth,
        std::uint64_t tick,std::uint64_t year,ReviewStamp& stamp,const Context& c,
        unsigned retirement_start=55) noexcept {
    return review_with_origin(seed,id,birth,0,tick,year,stamp,c,retirement_start);
}
}
