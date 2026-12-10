#pragma once
#include "polity_membership.hpp"
#include "multi_field.hpp"

namespace genesis::military::population {
// Provisional ordinary-polity ceiling: 2% of the actual affiliated living
// population, including children. Basis points allow later peace/threat/war
// policies without floating-point drift. No minimum-one exception.
inline constexpr unsigned ordinary_basis_points=200, maximum_basis_points=1500;
struct Policy {
    unsigned basis_points{ordinary_basis_points};
};
inline constexpr std::uint64_t target(std::uint64_t living,Policy policy={}) noexcept {
    if(policy.basis_points>maximum_basis_points)return 0;
    return (living/10000)*policy.basis_points+
           ((living%10000)*policy.basis_points)/10000;
}
struct Count {
    std::uint64_t living{},active{};
};
inline constexpr bool vacancy(Count count,Policy policy={}) noexcept {
    return count.active<target(count.living,policy);
}
inline Count count(const World& w,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        std::uint64_t organization) noexcept {
    Count result{};
    if(!organization)return result;
    // Enumerate authoritative membership anchors instead of probing
    // every living Pixel for a bed or workplace. The existing census
    // deduplicates IDs and excludes invalid/dead membership records.
    for(const auto& member:polity::census(w,sites,farms,homes))
        if(member.affiliation.polity==organization)++result.living;
    // Active service can outlive an affiliation anchor, so retain the
    // linear resident scan for service, without any membership lookup.
    for(unsigned n=0;n<w.descendant_count;++n){
        const auto& person=w.descendants[n];
        if(!person.health||person.id<3)continue;
        // Count living active service tied to the organization even if a
        // soldier has moved or temporarily lost residence affiliation.
        const auto& service_book=person.military_service;
        if(service_book.status==service::Status::active&&
           service_book.organization==organization)++result.active;
    }
    return result;
}
}
