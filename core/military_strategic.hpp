#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Strategic decision state belongs to unified lab profile"
#endif
#include "military_command.hpp"
#include "military_contest.hpp"

namespace genesis::military::strategic {
inline constexpr unsigned version=1;
inline constexpr std::uint64_t domain=UINT64_C(0x5354524154444543);
inline constexpr unsigned offices=construction::store_count;
struct Force {
    std::uint32_t ready{};
    std::uint64_t condition{},protection{},food{},water{};
};
inline bool valid(const Force& f) noexcept {
    return f.ready<=descendant_capacity&&f.condition>=f.ready&&
        f.condition<=std::uint64_t(f.ready)*UINT16_MAX&&
        f.protection<=std::uint64_t(f.ready)*UINT16_MAX&&
        f.food>=f.ready&&f.food<=std::uint64_t(f.ready)*3&&
        f.water==f.ready;
}
struct Decision {
    std::uint64_t tick{},id{},initiator{},defender{},chair{},term{},serial{};
    std::uint16_t faces{},roll{};
    Force attacking{},defending{};
};
// Directional office-pair slots prevent repeated decisions in the same
// government term. This is a bounded current decision ledger, not the
// required append-only history of actual wars.
struct Book {
    std::uint64_t decisions{};
    std::array<Decision,offices*offices> latest{};
};
inline constexpr std::size_t wire_limit=8+offices*offices*(7*8+2*2+2*(4+4*8));
inline unsigned draw(std::uint64_t seed,const Decision& d) noexcept {
    Rng root{seed^domain};Rng a{root.next()^d.initiator};
    Rng b{a.next()^d.defender};Rng c{b.next()^d.chair};
    Rng t{c.next()^d.term};Rng random{t.next()^d.serial};
    std::uint32_t roll{};random.bounded(probability::faces,roll);return roll;
}
inline bool approved(const Decision& d) noexcept {
    return d.id&&probability::succeeds(d.roll,d.faces);
}
inline bool empty(const Force& f) noexcept {
    return !f.ready&&!f.condition&&!f.protection&&!f.food&&!f.water;
}
inline bool valid(const Book& book,std::uint64_t seed,std::uint64_t tick,
        std::uint64_t next_id) noexcept {
    unsigned used=0;
    std::uint64_t newest=0;
    for(unsigned i=0;i<book.latest.size();++i){
        const auto& d=book.latest[i];
        if(!d.id){
            if(d.tick||d.initiator||d.defender||d.chair||d.term||d.serial||
               d.faces||d.roll||!empty(d.attacking)||!empty(d.defending))return false;
            continue;
        }
        if(i/offices==i%offices||!d.tick||d.tick>tick||d.id>book.decisions||
           !d.initiator||!d.defender||d.initiator==d.defender||
           d.initiator>d.term||d.defender>d.tick||d.term>d.tick||
           d.chair<3||d.chair>=next_id||!d.serial||
           !d.faces||d.faces>=probability::faces||d.roll!=draw(seed,d)||
           !d.attacking.ready||!valid(d.attacking)||!valid(d.defending))return false;
        for(unsigned j=0;j<i;++j)if(book.latest[j].id==d.id)return false;
        ++used;newest=std::max(newest,d.id);
    }
    return used<=book.decisions&&newest==book.decisions;
}
// Aggregate from the one real asset owner. Only the same actual eligible
// participant contributes readiness or protection; no civilian headcount.
inline Force snapshot(const equipment::Stock& stock,const World& w,
        std::uint64_t organization,const founder_policy::Sanctuary& eden) noexcept {
    Force f{};
    std::bitset<live_capacity> participants{};
    for(unsigned i=0;i<stock.count;++i){
        const auto& a=stock.assets[i];
        if(a.organization!=organization||!a.holder||a.kind!=equipment::Kind::primitive)continue;
        const auto slot=live_slot(w,a.holder);
        if(slot<2||slot>=live_capacity||participants[slot])continue;
        const auto& c=w.descendants[slot-2];
        if(!command::ready(w,c,eden)||c.military_service.organization!=organization)continue;
        participants.set(slot);++f.ready;f.condition+=a.condition;
        f.food+=c.carried.food;f.water+=c.carried.water;
    }
    for(unsigned i=0;i<stock.count;++i){
        const auto& a=stock.assets[i];
        if(a.organization!=organization||!a.holder||a.kind!=equipment::Kind::protective)continue;
        const auto slot=live_slot(w,a.holder);
        if(slot<live_capacity&&participants[slot])f.protection+=a.condition;
    }
    return f;
}
// Controlled strategic proposal, not a declaration or applied war.
// The initiating government must possess an actual mandate. A defender
// needs real political identity but does not have to approve the proposal.
template<class Farms>
inline bool decide(Book& book,const equipment::Stock& stock,const World& w,
        const discovery::State& knowledge,const construction::State& sites,
        const Farms& farms,const housing::State& homes,unsigned source,unsigned target,
        probability::BasisPoints baseline,std::int64_t modifier,
        const founder_policy::Sanctuary* eden) noexcept {
    if(!eden||!founder_policy::valid(*eden)||source>=offices||target>=offices||
       source==target||baseline<10||baseline>=probability::full||
       !valid(book,w.seed,w.tick,w.next_citizen_id)||book.decisions==UINT64_MAX||
       !equipment::valid_custody(stock,w))return false;
    const auto& a=food_council::at(farms,source);
    const auto& b=food_council::at(farms,target);
    const auto* chair=live_citizen(w,a.chair);
    const auto* defender=live_citizen(w,b.chair);
    if(!chair||!defender||a.store==b.store||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,source,eden)||
       !polity::current_authority(w,knowledge,sites,farms,homes,*defender,b.store,eden)||
       food_council::active_compact(w,knowledge,sites,farms,source,target,eden))return false;
    auto& prior=book.latest[source*offices+target];
    if(prior.id&&(prior.tick>=w.tick||
       (prior.initiator==a.store&&prior.defender==b.store&&prior.serial==a.formed)))return false;
    const auto exposure=technology_effects::signed_exposure(true,
        technology_effects::Die::d1000,baseline,modifier);
    if(!exposure.effective_faces||exposure.effective_faces>=probability::faces)return false;
    Decision d{w.tick,book.decisions+1,a.store,b.store,chair->id,a.since,a.formed,
        static_cast<std::uint16_t>(exposure.effective_faces),0,
        snapshot(stock,w,a.store,*eden),snapshot(stock,w,b.store,*eden)};
    if(!d.attacking.ready||!valid(d.attacking)||!valid(d.defending))return false;
    d.roll=static_cast<std::uint16_t>(draw(w.seed,d));
    prior=d;++book.decisions;return true;
}
// Candidate contest only: count-based strength is an explicit controlled
// test policy, not production calibration. Actual war must independently
// admit fresh participants and all consequences before resolving.
inline contest::Result preview(const Decision& d,std::uint64_t seed) noexcept {
    if(!approved(d)||d.roll!=draw(seed,d)||!valid(d.attacking)||!valid(d.defending))return {};
    return contest::resolve(seed,d.id,{d.initiator,d.attacking.ready},
                           {d.defender,d.defending.ready});
}
}
