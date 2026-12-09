#pragma once
#include "military_labor.hpp"

namespace genesis::military::admission {
// Explicit laboratory policy. No default thresholds or automatic grants.
// Individual D100 decisions are stable within a mandate, rather than
// rerolling every tick until an unwilling Pixel eventually accepts.
struct Policy {unsigned minimum_strength{},minimum_inclination{},base_faces{};};
inline constexpr unsigned version=1;
inline constexpr std::uint64_t domain=UINT64_C(0x564f4c554e544531);
inline bool valid_policy(const Policy& p) noexcept {
    return p.minimum_strength>=1&&p.minimum_strength<=100&&
           p.minimum_inclination>=1&&p.minimum_inclination<=100&&
           p.base_faces>=1&&p.base_faces<=99;
}
struct Decision {unsigned strength{},inclination{},faces{},roll{};};
inline Decision decide(const World& w,const Citizen& applicant,std::uint64_t organization,
        std::uint64_t mandate_since,const Policy& p) noexcept {
    if(!valid_policy(p)||!organization||!mandate_since||mandate_since>w.tick||
       applicant.id<3||!discovery::available(applicant)||is_ill(applicant)||
       applicant.birth_tick>w.tick||biological_age_years(applicant,w.tick)<18)return {};
    const auto strength=effective_score(applicant,applicant.strength,w.tick,Capability::strength)*
        unsigned(applicant.health)/100;
    const auto inclination=unsigned(applicant.combat_inclination);
    if(strength<p.minimum_strength||inclination<p.minimum_inclination||inclination>100)return {};
    // Explicit provisional laboratory acceptance curve, not historical
    // calibration. Even maximal inclination retains a refusal face.
    const auto faces=std::max(1u,p.base_faces*inclination/100);
    Rng root{w.seed^domain};Rng person{root.next()^applicant.id};
    Rng polity_rng{person.next()^organization};Rng random{polity_rng.next()^mandate_since};
    std::uint32_t roll{};
    if(!random.bounded(100,roll))return {};
    return {strength,inclination,faces,roll+1};
}
// No partial issue. Fresh preflight, actual consent, local unissued
// manufactured equipment and existing rations all precede publication.
// Rations remain carried and ordinary survival owns their consumption.
inline bool enlist(World& w,const discovery::State& knowledge,const construction::State& sites,
        const multi_field::State& farms,const housing::State& homes,
        const infrastructure::Responsibilities& shelters,equipment::Book& stock,
        const Citizen& chair,Citizen& applicant,std::uint64_t organization,std::uint64_t asset,
        const founder_policy::Sanctuary* sanctuary,const Policy& policy,Decision& decision) noexcept {
    decision={};
    const auto candidate=labor::prepare_enlistment(w,knowledge,sites,farms,homes,shelters,
        chair,applicant,organization,sanctuary);
    if(!candidate.pixel)return false;
    const auto* item=equipment::find(stock,asset);
    if(!item||item->kind!=equipment::Kind::basic||!item->producer||
       !item->production_community||item->holder||item->organization!=organization||
       item->tile!=unsigned(applicant.y)*width+applicant.x||item->changed_tick>=w.tick)return false;
    decision=decide(w,applicant,organization,candidate.mandate_since,policy);
    if(!decision.roll||decision.roll>decision.faces)return false;
    auto staged=applicant;
    staged.military_service=candidate.service_book;
    auto& b=staged.military_service;
    b.admission={asset,chair.id,candidate.mandate_since,
        static_cast<std::uint8_t>(decision.strength),static_cast<std::uint8_t>(decision.inclination),
        static_cast<std::uint8_t>(decision.faces),static_cast<std::uint8_t>(decision.roll)};
    if(!valid_military_service(staged,w.tick)||!service::runtime_admitted(b)||
       !equipment::issue(stock,w,asset,organization,applicant))return false;
    applicant.military_service=b;
    project_labor::used(w,applicant.id);
    return true;
}
// Verify cross-owner custody at canonical integrated boundaries. A
// historical term retains its receipt even after the item is retired.
// No active service may reference a foreign, missing or duplicate load.
inline bool valid_custody(const World& w,const equipment::Book& stock) noexcept {
    if(!equipment::valid(w,stock))return false;
    for(unsigned n=0;n<w.descendant_count;++n){
        const auto& c=w.descendants[n];const auto& b=c.military_service;
        if(b.status==service::Status::never)continue;
        if(!service::runtime_admitted(b)||b.admission.asset>stock.received||
           b.admission.chair>=w.next_citizen_id)return false;
        if(b.status!=service::Status::active)continue;
        const auto id=b.admission.asset;
        unsigned lo=0,hi=stock.count;
        while(lo<hi){const auto mid=lo+(hi-lo)/2;
            if(stock.assets[mid].id<id)lo=mid+1;else hi=mid;}
        if(lo>=stock.count)return false;
        const auto& a=stock.assets[lo];
        if(a.id!=id||a.holder!=c.id||a.organization!=b.organization||
           a.kind!=equipment::Kind::basic||!a.producer||
           a.received_tick>=b.enlisted||a.changed_tick<b.enlisted)return false;
    }
    return true;
}
}
