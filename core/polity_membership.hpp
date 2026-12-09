#pragma once
#include "food_council.hpp"
#include "housing_occupancy.hpp"

namespace genesis::polity {
// One identity per established physical reserve, independent of its chair.
// Membership is derived from the existing persisted owners, not a second
// population list, a proximity claim on strangers or a random assignment.
inline constexpr unsigned version=2;
enum class Source : unsigned { none,store,field,residence };
struct Membership {
    std::uint64_t polity{},anchor{};
    Source source{};
};
inline bool operator==(const Membership& a,const Membership& b) noexcept {
    return a.polity==b.polity&&a.anchor==b.anchor&&a.source==b.source;
}
struct Member {
    std::uint64_t id{};
    Membership affiliation{};
};
inline bool operator==(const Member& a,const Member& b) noexcept {
    return a.id==b.id&&a.affiliation==b.affiliation;
}
// Only actual occupied beds and staffed workplaces can create membership.
// Capacity depends on the existing physical catalog, never lifetime IDs.
inline constexpr unsigned member_capacity=construction::site_count*housing::beds_per_hut+
    construction::store_count+construction::field_count;
using Census=std::array<Member,member_capacity>;
template<class Farms>
inline std::uint64_t identity(const construction::State& sites,const Farms& farms,
                              unsigned i) noexcept {
    if(i>=construction::store_count||!food_council::at(farms,i).formed)return 0;
    const auto& store=sites.sites[construction::store_slot(i)];
    return store.stage==construction::Stage::complete?store.started:0;
}
template<class Farms>
inline Membership membership(const World& w,const construction::State& sites,
        const Farms& farms,const housing::State& homes,const Citizen& c) noexcept {
    if(c.id<3||!c.health||live_citizen(w,c.id)!=&c)return {};
    // Primary staffed workplaces establish exclusive affiliation even
    // when the worker's actual home lies in another settlement.
    for(unsigned i=0;i<construction::store_count;++i){
        const auto id=identity(sites,farms,i);
        const auto manager=i?farms.extra_storekeepers[i-1].manager:farms.storekeeper.manager;
        if(id&&manager==c.id)return {id,id,Source::store};
    }
    for(unsigned field=0;field<farms.roles.size();++field){
        if(farms.roles[field].manager!=c.id)continue;
        const auto owner=food_council::owner(farms,field);
        const auto id=identity(sites,farms,owner);
        const auto& plot=sites.sites[construction::field_slot(field)];
        if(id&&plot.stage==construction::Stage::complete&&plot.started)
            return {id,plot.started,Source::field};
    }
    const auto home=housing::home(homes,c.id);
    if(home<0)return {};
    const auto& hut=sites.sites[unsigned(home)];
    if(hut.stage!=construction::Stage::complete||!hut.started)return {};
    unsigned distance=workplace_responsibility::local_radius+1;
    std::uint64_t chosen=0;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto id=identity(sites,farms,i);
        if(!id)continue;
        const auto& store=sites.sites[construction::store_slot(i)];
        const auto d=unsigned(std::abs(int(hut.tile%width)-int(store.tile%width))+
                              std::abs(int(hut.tile/width)-int(store.tile/width)));
        if(d<distance){distance=d;chosen=id;}
    }
    return chosen?Membership{chosen,hut.started,Source::residence}:Membership{};
}
template<class Farms>
inline Census census(const World& w,const construction::State& sites,
        const Farms& farms,const housing::State& homes) noexcept {
    Census result{};
    unsigned used=0;
    const auto admit=[&](std::uint64_t id) noexcept {
        if(id<3)return;
        for(unsigned i=0;i<used;++i)if(result[i].id==id)return;
        const auto* person=live_citizen(w,id);
        if(!person)return;
        const auto actual=membership(w,sites,farms,homes,*person);
        if(actual.polity)result[used++]={id,actual};
    };
    for(unsigned i=0;i<construction::store_count;++i)
        admit(i?farms.extra_storekeepers[i-1].manager:farms.storekeeper.manager);
    for(const auto& role:farms.roles)admit(role.manager);
    for(const auto& hut:homes.beds)for(const auto& bed:hut)admit(bed.id);
    std::sort(result.begin(),result.begin()+used,
        [](const Member& a,const Member& b) noexcept{return a.id<b.id;});
    return result;
}
// This is a local cooperative authority, not yet a military commission,
// election or criminal justice mandate. Vacant chairs have no authority.
template<class Farms>
inline bool authorizes(const World& w,const construction::State& sites,
        const Farms& farms,const housing::State& homes,const Citizen& actor,
        std::uint64_t organization) noexcept {
    if(!organization||membership(w,sites,farms,homes,actor).polity!=organization)return false;
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& council=food_council::at(farms,i);
        if(council.store==organization&&council.chair==actor.id&&
           food_council::near(actor,sites.sites[construction::store_slot(i)])
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
           &&!civilization_collapse::blocked(w,sites.sites[construction::store_slot(i)].tile)
#endif
           )return true;
    }
    return false;
}
// Decisions that need current authority must revalidate the actual staffed
// jurisdiction against knowledge, not just the persisted chair ID. This
// remains cooperative authority; it is not a military commission.
template<class Farms>
inline bool current_authority(const World& w,const discovery::State& knowledge,
        const construction::State& sites,const Farms& farms,const housing::State& homes,
        const Citizen& actor,std::uint64_t organization,
        const founder_policy::Sanctuary* sanctuary) noexcept {
    if(!authorizes(w,sites,farms,homes,actor,organization)||
       !food_council::valid_all(farms,w.tick))return false;
    const auto live=food_council::jurisdictions(w,knowledge,sites,farms,sanctuary);
    for(unsigned i=0;i<construction::store_count;++i){
        const auto& council=food_council::at(farms,i);
        if(council.store==organization&&council.chair==actor.id)
            return food_council::matches(council,live[i]);
    }
    return false;
}
}
