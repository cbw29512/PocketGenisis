#pragma once
#include "polity_membership.hpp"
#include "multi_field.hpp"
#include "land_movement.hpp"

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

// Demographic catchment is not citizenship. A bed or workplace anchor
// takes precedence; otherwise use actual land position and the existing
// local institutional radius. Overlap resolves to the nearest store,
// then physical slot order, exactly as residence affiliation does.
// Derived counts only: no persistent roster or authority changes.
struct RegionalCounts {
    std::array<std::uint64_t,construction::store_count> organizations{};
    std::array<Count,construction::store_count> totals{};
    Count for_organization(std::uint64_t organization) const noexcept {
        if(organization)for(unsigned i=0;i<organizations.size();++i)
            if(organizations[i]==organization)return totals[i];
        return {};
    }
};
inline RegionalCounts regional_counts(const World& w,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const founder_policy::Sanctuary* sanctuary=nullptr) noexcept {
    RegionalCounts out{};
    if(sanctuary&&!founder_policy::valid(*sanctuary))return out;
    for(unsigned i=0;i<out.organizations.size();++i){
        const auto& office=food_council::at(farms,i);
        const auto id=polity::identity(sites,farms,i);
        if(office.chair&&id&&office.store==id)out.organizations[i]=id;
    }
    const auto members=polity::census(w,sites,farms,homes);
    unsigned anchored=0;
    // Descendants and nonempty census entries are sorted by stable ID.
    // Walk the anchor cursor once, avoiding a membership search per Pixel.
    for(unsigned n=0;n<w.descendant_count;++n){
        const auto& c=w.descendants[n];
        if(c.id<3||!c.health)continue;
        while(anchored<members.size()&&members[anchored].id&&
              members[anchored].id<c.id)++anchored;
        const auto affiliation=anchored<members.size()&&members[anchored].id==c.id?
            members[anchored].affiliation.polity:0;
        const auto& book=c.military_service;
        if(book.status==service::Status::active)
            for(unsigned i=0;i<out.organizations.size();++i)
                if(out.organizations[i]&&out.organizations[i]==book.organization)
                    ++out.totals[i].active;
        if(sanctuary&&founder_policy::contains(*sanctuary,c.x,c.y))continue;
        unsigned chosen=construction::store_count;
        if(affiliation){
            for(unsigned i=0;i<out.organizations.size();++i)
                if(out.organizations[i]==affiliation){chosen=i;break;}
        }else if(land_walkable(w,c.x,c.y)){
            unsigned best=workplace_responsibility::local_radius+1;
            for(unsigned i=0;i<out.organizations.size();++i){
                if(!out.organizations[i])continue;
                const auto& site=sites.sites[construction::store_slot(i)];
                const auto d=workplace_responsibility::distance(c,site);
                if(d<best){best=d;chosen=i;}
            }
        }
        if(chosen<out.totals.size())++out.totals[chosen].living;
    }
    return out;
}
}
