#pragma once
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Strategic decision state belongs to unified lab profile"
#endif
#include "military_command.hpp"
#include "military_contest.hpp"
#include "military_history_cursor.hpp"
#include <vector>

namespace genesis::military::strategic {
inline constexpr unsigned version=5;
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
// Directional office-pair slots are a derived cache of append-only
// proposal history. Allocate only when an actual decision occurs.
// A full ledger refuses another proposal, never overwrites evidence.
inline constexpr std::size_t history_limit=history_capacity;
struct Entry {std::uint32_t pair{};Decision decision{};};
inline constexpr std::uint64_t peace_domain=UINT64_C(0x5045414345524556);
struct Consent {
    std::uint64_t chair{},term{},serial{};
    std::uint16_t faces{},roll{};
};
struct Peace {
    std::uint64_t decision{},tick{},duration{},until{};
    Consent a{},b{};
};
inline unsigned peace_draw(std::uint64_t seed,std::uint64_t decision,
        std::uint64_t polity,const Consent& consent) noexcept {
    Rng root{seed^peace_domain};Rng event{root.next()^decision};
    Rng local{event.next()^polity};Rng chair{local.next()^consent.chair};
    Rng term{chair.next()^consent.term};Rng rng{term.next()^consent.serial};
    std::uint32_t roll{};rng.bounded(probability::faces,roll);return roll;
}
inline bool agrees(const Consent& c) noexcept {
    return c.faces&&probability::succeeds(c.roll,c.faces);
}
struct Book {
    std::uint64_t decisions{};
    // Durable absolute proposal prefix; latest cache survives retirement.
    std::uint64_t retired{},retired_tick{},retired_hash{history_cursor::initial};
    history_cursor::Cursor retired_peace{};
    std::array<Decision,offices*offices> latest{};
    std::vector<Entry> history{};
    std::vector<Peace> peace{};
};
inline constexpr std::size_t decision_bytes=7*8+2*2+2*(4+4*8);
inline constexpr std::size_t wire_limit=48+offices*offices*decision_bytes+
    4+history_limit*(4+decision_bytes+4*8+2*(3*8+2*2));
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
inline bool same(const Force& a,const Force& b) noexcept {
    return a.ready==b.ready&&a.condition==b.condition&&a.protection==b.protection&&
        a.food==b.food&&a.water==b.water;
}
inline bool same(const Decision& a,const Decision& b) noexcept {
    return a.tick==b.tick&&a.id==b.id&&a.initiator==b.initiator&&a.defender==b.defender&&
        a.chair==b.chair&&a.term==b.term&&a.serial==b.serial&&a.faces==b.faces&&
        a.roll==b.roll&&same(a.attacking,b.attacking)&&same(a.defending,b.defending);
}
inline bool repeat(const Decision& prior,const Decision& d) noexcept {
    return prior.id&&(prior.tick>=d.tick||
        (prior.initiator==d.initiator&&prior.defender==d.defender&&prior.serial==d.serial));
}
// Stable lifetime IDs are not resident vector indices.
inline const Entry* entry(const Book& book,std::uint64_t id) noexcept {
    if(id<=book.retired||id-book.retired>book.history.size())return nullptr;
    return &book.history[static_cast<std::size_t>(id-book.retired-1)];
}
inline bool valid_entry(const Entry& e,std::uint64_t seed,std::uint64_t tick,
        std::uint64_t next_id) noexcept {
    const auto& d=e.decision;
    return e.pair<offices*offices&&e.pair/offices!=e.pair%offices&&
        d.id&&d.tick&&d.tick<=tick&&d.initiator&&d.defender&&d.initiator!=d.defender&&
        d.initiator<=d.term&&d.defender<=d.tick&&d.term<=d.tick&&
        d.chair>=3&&d.chair<next_id&&d.serial&&d.faces&&
        d.faces<probability::faces&&d.roll==draw(seed,d)&&
        d.attacking.ready&&valid(d.attacking)&&valid(d.defending);
}
// The same deterministic consent validator is used for resident and
// retired records. No re-rolling or inferred diplomatic outcomes.
inline bool valid_peace(const Peace& p,const Decision& d,std::uint64_t seed,
        std::uint64_t tick,std::uint64_t next_id) noexcept {
    if(!approved(d)||p.decision!=d.id||p.tick!=d.tick||p.tick>tick||
       !p.duration||p.duration>UINT64_MAX-p.tick)return false;
    const auto consent=[&](const Consent& c,std::uint64_t polity) noexcept {
        return c.chair>=3&&c.chair<next_id&&c.term>=polity&&c.term<=p.tick&&
            c.serial&&c.faces&&c.faces<probability::faces&&
            c.roll==peace_draw(seed,p.decision,polity,c);
    };
    return consent(p.a,d.initiator)&&consent(p.b,d.defender)&&p.a.chair!=p.b.chair&&
        p.until==(agrees(p.a)&&agrees(p.b)?p.tick+p.duration:0);
}
inline bool valid(const Book& book,std::uint64_t seed,std::uint64_t tick,
        std::uint64_t next_id) noexcept {
    if(book.history.size()>history_limit||book.retired>book.decisions||
       book.history.size()!=book.decisions-book.retired||
       book.peace.size()>book.history.size()||book.retired_tick>tick||
       !history_cursor::valid(book.retired_peace)||book.retired_peace.count>book.retired||
       bool(book.retired)!=bool(book.retired_tick)||
       (!book.retired&&book.retired_hash!=history_cursor::initial))return false;
    std::array<Decision,offices*offices> reconstructed{};
    // Latest archived proposals still prevent repeat actions. The host
    // independently rebuilds the entire cache from durable receipts.
    for(unsigned i=0;i<reconstructed.size();++i){
        const auto& d=book.latest[i];
        if(d.id&&d.id<=book.retired){
            if(!valid_entry({i,d},seed,book.retired_tick,next_id))return false;
            reconstructed[i]=d;
        }
    }
    std::uint64_t previous_tick=book.retired_tick;
    for(std::size_t n=0;n<book.history.size();++n){
        const auto& e=book.history[n];const auto& d=e.decision;
        if(!valid_entry(e,seed,tick,next_id)||d.id!=book.retired+n+1||
           d.tick<previous_tick||(book.retired&&d.tick==book.retired_tick)||
           repeat(reconstructed[e.pair],d))return false;
        reconstructed[e.pair]=d;previous_tick=d.tick;
    }
    for(unsigned i=0;i<reconstructed.size();++i)
        if(!same(reconstructed[i],book.latest[i]))return false;
    std::uint64_t last=0,peace_tick=0;
    for(const auto& p:book.peace){
        const auto* source=entry(book,p.decision);
        if(p.decision<=last||!source||p.tick<peace_tick||
           p.tick>tick||!p.duration||p.duration>UINT64_MAX-p.tick)return false;
        const auto& d=source->decision;
        if(!valid_peace(p,d,seed,tick,next_id))return false;
        last=p.decision;peace_tick=p.tick;
    }
    return true;
}
// A ceasefire binds the real two institutions for its recorded duration.
// No territory, resources or civilian allegiance is transferred.
inline bool ceasefire(const Book& book,std::uint64_t a,std::uint64_t b,
        std::uint64_t tick) noexcept {
    for(auto i=book.peace.rbegin();i!=book.peace.rend();++i){
        const auto* source=entry(book,i->decision);
        if(!i->until||i->tick>tick||tick>=i->until||!source)continue;
        const auto& d=source->decision;
        if((d.initiator==a&&d.defender==b)||(d.initiator==b&&d.defender==a))return true;
    }
    return false;
}
// Aggregate from the one real asset owner. Only the same actual eligible
// participant contributes readiness or protection; no civilian headcount.
inline Force snapshot(const equipment::Stock& stock,const World& w,
        std::uint64_t organization,const founder_policy::Sanctuary& eden) noexcept {
    Force f{};
    if(stock.count>equipment::capacity)return f;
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
       !valid(book,w.seed,w.tick,w.next_citizen_id)||book.history.size()>=history_limit||
       book.decisions==UINT64_MAX||
       !equipment::valid_custody(stock,w))return false;
    const auto& a=food_council::at(farms,source);
    const auto& b=food_council::at(farms,target);
    const auto* chair=live_citizen(w,a.chair);
    const auto* defender=live_citizen(w,b.chair);
    if(!chair||!defender||a.store==b.store||
       !mandate::authorized(w,knowledge,sites,farms,homes,*chair,source,eden)||
       !polity::current_authority(w,knowledge,sites,farms,homes,*defender,b.store,eden)||
       ceasefire(book,a.store,b.store,w.tick)||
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
    // Allocation failure is a refused transaction, not missing history.
    try{book.history.push_back({source*offices+target,d});}
    catch(...){return false;}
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
