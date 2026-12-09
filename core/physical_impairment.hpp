#pragma once
#include <cstdint>
namespace genesis::injury {
// Lasting physical loss is not natal potential or temporary health damage.
struct Impairment {std::uint64_t tick{},event{};std::uint8_t percent{};};
inline constexpr unsigned version_impairment=1,maximum_impairment=99;
inline constexpr bool valid_impairment(const Impairment& b,std::uint64_t actor,
        std::uint64_t arrival,std::uint64_t observed) noexcept {
    if(!b.percent)return !b.tick&&!b.event;
    return actor>=3&&b.percent<=maximum_impairment&&b.tick&&b.event&&
        b.tick>=arrival&&b.tick<=observed;
}
inline constexpr unsigned accumulate_impairment(unsigned before,unsigned added) noexcept {
    return before>=maximum_impairment||added>=maximum_impairment-before?
        maximum_impairment:before+added;
}
inline constexpr unsigned physical_score(unsigned score,const Impairment& b) noexcept {
    return b.percent<=maximum_impairment?score*(100-b.percent)/100:0;
}
inline bool commit_impairment(Impairment& b,std::uint64_t actor,std::uint64_t arrival,
        std::uint64_t tick,std::uint64_t event,unsigned added) noexcept {
    if(!valid_impairment(b,actor,arrival,tick)||actor<3||!event||!tick||tick<arrival||
       !added||added>maximum_impairment||tick<b.tick||(tick==b.tick&&event<=b.event))return false;
    b={tick,event,static_cast<std::uint8_t>(accumulate_impairment(b.percent,added))};
    return true;
}
}
