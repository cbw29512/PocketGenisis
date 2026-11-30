#pragma once
#ifdef PG_WILDLIFE_AGE_PROBE
#include "wildlife_age.hpp"
#endif
// Aggregate short-term reserves, in quarter units of existing ration demand.
// These are intentionally coarse physiological proxies, not measured species
// metabolism. All moves and removals transfer/discard proportional reserves.
namespace genesis::wildlife::condition {
inline constexpr unsigned food_pulses=3,water_pulses=1;
inline unsigned share(unsigned stock,unsigned count,unsigned moved) noexcept {
    return count?stock*moved/count:0;
}
template<class TileType>
inline void remove(TileType& t,std::size_t k,unsigned n) noexcept {
    const unsigned before=t.count[k];
    t.food_reserve[k]-=share(t.food_reserve[k],before,n);
    t.water_reserve[k]-=share(t.water_reserve[k],before,n);
#ifdef PG_WILDLIFE_AGE_PROBE
    age::remove(t,k,n);
#endif
    t.count[k]-=n;
}
template<class TileType>
inline void move(TileType& from,TileType& to,std::size_t k,unsigned n) noexcept {
    to.food_reserve[k]+=share(from.food_reserve[k],from.count[k],n);
    to.water_reserve[k]+=share(from.water_reserve[k],from.count[k],n);
#ifdef PG_WILDLIFE_AGE_PROBE
    age::receive(to,k,age::partition(from,k,n));
#endif
    remove(from,k,n);to.count[k]+=n;
}
inline unsigned request(unsigned required,unsigned reserve,unsigned pulses) noexcept {
    // Refill at most one maintenance ration per pulse; never consume an
    // arbitrary stock just because the reserve is empty.
    const auto cap=required*pulses;
    const auto gap=cap>reserve?cap-reserve:0;
    return (required+std::min(required,gap)+3)/4;
}
struct Result {unsigned food_deficit{},water_deficit{};};
inline unsigned balance(std::uint16_t& reserve,unsigned intake,unsigned required,unsigned pulses) noexcept {
    const auto total=unsigned(reserve)+4u*intake;
    reserve=static_cast<std::uint16_t>(std::min(required*pulses,total>required?total-required:0u));
    return total<required?required-total:0u;
}
inline unsigned mortality(unsigned deficit,unsigned weight,std::uint64_t tick,
                          std::size_t tile,std::size_t k) noexcept {
    const auto den=8u*weight;
    return deficit/den+unsigned((tick/600+tile+k)%den<deficit%den);
}
}
