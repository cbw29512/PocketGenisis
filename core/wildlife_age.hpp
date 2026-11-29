#pragma once
#include "wildlife_breeding.hpp"
namespace genesis::wildlife::age {
// Coarse juvenile cohorts. At each species-specific boundary older young
// mature and recent births move into the older cohort. Births occur AFTER
// the boundary. Actual maturation spans one to two boundary intervals.
// Generic species labels mean these are provisional life-history proxies.
inline constexpr std::array<unsigned,species_count> interval{{
    21600,10800,21600,43200,14400,43200,86400
}};
template<class T> inline unsigned adults(const T& t,std::size_t k) noexcept {
    return t.count[k]-t.young[k]-t.older_young[k];
}
template<class T> inline void mature(T& t,std::size_t k,std::uint64_t tick) noexcept {
    if(tick&&tick%interval[k]==0){
        t.older_young[k]=t.young[k];t.young[k]=0;
    }
}
struct Transfer {unsigned young{},older{};};
template<class T> inline Transfer partition(const T& t,std::size_t k,unsigned n) noexcept {
    const unsigned total=t.count[k];
    if(!total)return {};
    // Cumulative rounded shares: exact total, no duplication or underflow.
    const auto prefix=[&](unsigned c){return (c*n+total/2)/total;};
    const auto y=prefix(t.young[k]);
    return {y,prefix(t.young[k]+t.older_young[k])-y};
}
template<class T> inline void remove(T& t,std::size_t k,unsigned n) noexcept {
    const auto part=partition(t,k,n);
    t.young[k]-=part.young;t.older_young[k]-=part.older;
}
template<class T> inline void receive(T& t,std::size_t k,Transfer part) noexcept {
    t.young[k]+=part.young;t.older_young[k]+=part.older;
}
inline unsigned recruits(unsigned adults,unsigned room,std::size_t k,
                         std::uint64_t tick,std::size_t tile) noexcept {
    if(adults<2)return 0;
    const unsigned numerator=adults*breeding_candidate[k].recruits_per_four;
    // No minimum-one bonus for splitting groups. Stable hashed rounding
    // approximates the fractional expected count without extra RNG state.
    std::uint64_t h=tick^((tile+1)*0x9e3779b97f4a7c15ULL)^((k+1)*0xbf58476d1ce4e5b9ULL);
    h=(h^(h>>30))*0xbf58476d1ce4e5b9ULL;
    h=(h^(h>>27))*0x94d049bb133111ebULL;h^=h>>31;
    return std::min(room,numerator/4+unsigned(h%4<numerator%4));
}
}
